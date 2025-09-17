#include "ameba_soc.h"
#include "device.h"
#include "gpio_api.h"
#include "gpio_irq_api.h"
#include "pwmout_api.h"
#include "timer_api.h"
#include "us_ticker_api.h"
#include "os_wrapper.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "Fan_motor.h"

// Pid controller structure

typedef struct {
    float kp, ki, kd;                 // Pid parameters

    int32_t max_output, min_output;   // Output Limit

    float err_integral;              // Points accumulation

    int32_t last_error;             //Last error

} pid_control_block_t;

// Fg signal runtime data

typedef struct {
    uint32_t pulse_cnt;      //Pulse Count

    uint32_t start_time_us; //Start time

    volatile bool isr_lock; //Interrupt lock

    bool is_first_edge;     //First Edge Sign

    uint32_t last_pulse_interval; //Previous pulse interval

    uint32_t total_accumulated_time; //Total cumulative time of 12 pulses


    uint32_t min_pulse_interval;     // Minimum pulse interval (anti-jammer)

    uint32_t timeout_timestamp;      // Timeout time stamp

    uint8_t consecutive_noise_cnt;   // Continuous noise counting

    bool timeout_active;             // Whether the timeout timer is activated

} fan_fg_runtime_t;

// Configuration parameters

#define FG_MIN_PULSE_INTERVAL_US    2000    // Minimum pulse interval (corresponding to maximum speed limit)

#define FG_MAX_NOISE_COUNT          3       // Maximum number of continuous noise ignored

#define FG_TIMEOUT_US              100000   // 100ms timeout


// Fan speed runtime data

typedef struct {
    bool auto_mode;
    int real_speed;
    int speed;
    int auto_speed;
    bool te_mode_active;
    int te_rpm;
    int realtime_rpm;
    int filtered_rpm;
    int target_rpm;
    int current_duty;
    pid_control_block_t pcb; //Pid control block

} fan_speed_runtime_t;

// Global variables

static const int *rpm_table = NULL;
static int table_size = 0;
static fan_fg_runtime_t fg;
static fan_speed_runtime_t fan_speed_runtime;

// Rtos related

static rtos_task_t fan_speed_task_handle = NULL;
static rtos_sema_t fan_speed_sema = NULL;

// Hardware interface

static pwmout_t fan_pwm;
static gpio_irq_t fan_fg_irq;
static gtimer_t timeout_timer;

//========================================= PID controller implementation ====================================


void pid_control_block_init(pid_control_block_t *pcb, float kp, float ki, float kd, 
                           int32_t max_output, int32_t min_output)
{
    pcb->kp = kp;
    pcb->ki = ki;
    pcb->kd = kd;
    pcb->max_output = max_output;
    pcb->min_output = min_output;
    pcb->err_integral = 0;
    pcb->last_error = 0;
}

void pid_reset(pid_control_block_t *pcb)
{
    pcb->err_integral = 0;
    pcb->last_error = 0;
}

int32_t pid_iterate(pid_control_block_t *pcb, int32_t target_value, int32_t feedback_value)
{
    int32_t output = 0;
    int32_t error = target_value - feedback_value;
    int32_t err_delta = error - pcb->last_error; //The difference between this error and the last error (differential term)

    pcb->err_integral += error;                  //Cumulative Error (integrated term)

    
    // Pid calculation

    output = (int32_t)(pcb->kp * error + pcb->ki * pcb->err_integral + pcb->kd * err_delta);
    pcb->last_error = error;
    
    // Limit the output range to prevent integral saturation

    if(output >= pcb->max_output) {
        pcb->err_integral -= error; //Revoke this accumulation of points

        output = pcb->max_output;
    } else if(output <= pcb->min_output) {
        pcb->err_integral -= error; //Revoke this accumulation of points

        output = pcb->min_output;
    }
    
    return output;
}

//====================================== Median filter ============================================


static int compare_int(const void *a, const void *b) {
    return (*(int*)a - *(int*)b);
}

int fan_rpm_median_filter(int rpm)
{
    #define FILTER_SIZE 9
    static int rpm_buffer[FILTER_SIZE];
    static int rpm_index = 0;

    rpm_buffer[rpm_index] = rpm;
    rpm_index = (rpm_index + 1) % FILTER_SIZE;

    int sorted_buffer[FILTER_SIZE];
    memcpy(sorted_buffer, rpm_buffer, sizeof(rpm_buffer));
    qsort(sorted_buffer, FILTER_SIZE, sizeof(int), compare_int);

    if(FILTER_SIZE % 2 == 0) {
        return (sorted_buffer[FILTER_SIZE / 2] + sorted_buffer[FILTER_SIZE / 2 - 1]) / 2;
    } else {
        return sorted_buffer[FILTER_SIZE / 2];  
    }
}

//===============================================================================


void timeout_timer_handler(uint32_t id)
{
    UNUSED(id);
    
    uint32_t current_time = us_ticker_read();
    
    // Check whether the timeout is really timed out (avoid misjudgment caused by timer delay)

    if (current_time >= fg.timeout_timestamp) {
        if (!fg.isr_lock) {
            fg.is_first_edge = true;
            fg.pulse_cnt = 0;
            fg.consecutive_noise_cnt = 0;
            fg.timeout_active = false;
            
            // Notify the main task to process timeout -send using normal semaphores

            if (fan_speed_sema != NULL) {
                rtos_sema_give(fan_speed_sema);
            }
        } else {
            // If the calculation is in progress, the delay is 10ms and the check is done again

            gtimer_start_one_shout(&timeout_timer, 10000, timeout_timer_handler, NULL);
        }
    } else {
        // Reset the timer to the correct timeout

        uint32_t remaining_time = fg.timeout_timestamp - current_time;
        gtimer_start_one_shout(&timeout_timer, remaining_time, timeout_timer_handler, NULL);
    }
}

//===============================================================================
// Inline function -restart timeout monitoring

static inline void restart_timeout_monitor(fan_fg_runtime_t *fg_data, uint32_t current_time)
{
    fg_data->timeout_timestamp = current_time + FG_TIMEOUT_US;
    if (!fg_data->timeout_active) {
        fg_data->timeout_active = true;
        // Only start the timer at first startup to avoid frequent start and stop

        gtimer_stop(&timeout_timer);
        gtimer_start_one_shout(&timeout_timer, FG_TIMEOUT_US, timeout_timer_handler, NULL);
    }
}

// Optimized interrupt handling function

void fan_fg_isr_handler(uint32_t id, gpio_irq_event event)
{
    UNUSED(id);
    UNUSED(event);
    
    uint32_t current_time = us_ticker_read();
    
    // Quick exit check

    if (fg.isr_lock) {
        return;
    }
    
    // First Edge Processing -Simplified Logic

    if (fg.is_first_edge) {
        fg.is_first_edge = false;
        fg.start_time_us = current_time;
        fg.last_pulse_interval = 0xFFFFFFFF;
        fg.total_accumulated_time = 0;
        fg.pulse_cnt = 0;
        fg.consecutive_noise_cnt = 0;
        
        restart_timeout_monitor(&fg, current_time);
        return;
    }
    
    uint32_t pulse_interval = current_time - fg.start_time_us;
    
    // Improved anti-interference logic
    // 1. Absolute minimum interval check (hardware physical limitation)

    if (pulse_interval < FG_MIN_PULSE_INTERVAL_US) {
        fg.consecutive_noise_cnt++;
        if (fg.consecutive_noise_cnt >= FG_MAX_NOISE_COUNT) {
            // Too much continuous noise, which may be a hardware problem, reset state

            fg.is_first_edge = true;
            fg.consecutive_noise_cnt = 0;
        }
        return;
    }
    
    // 2. Relative interval check (based on historical data)

    if (fg.last_pulse_interval != 0xFFFFFFFF) {
        // Use a more reasonable threshold: it cannot be less than 1/3 of the last interval, it cannot be greater than 3 times

        uint32_t min_threshold = fg.last_pulse_interval / 3;
        uint32_t max_threshold = fg.last_pulse_interval * 3;
        
        if (pulse_interval < min_threshold || pulse_interval > max_threshold) {
            fg.consecutive_noise_cnt++;
            if (fg.consecutive_noise_cnt >= FG_MAX_NOISE_COUNT) {
                fg.is_first_edge = true;
                fg.consecutive_noise_cnt = 0;
            }
            return;
        }
    }
    
    // Effective pulse processing

    fg.consecutive_noise_cnt = 0;  // Reset the noise count

    fg.pulse_cnt++;
    fg.total_accumulated_time += pulse_interval;
    fg.last_pulse_interval = pulse_interval;
    fg.start_time_us = current_time;
    
    restart_timeout_monitor(&fg, current_time);
    
    // Full cycle detection -send semaphore only if needed

    if (fg.pulse_cnt >= FAN_FG_PULSE_PER_CYCLE) {
        if (fan_speed_sema != NULL) {
            // Use isr to safe semaphore send

            rtos_sema_give(fan_speed_sema);
        }
    }
}

//=====================================================================================


void fan_speed_control_task(void *param)
{
    UNUSED(param);

    uint32_t pulse_cnt, total_time_us;
     bool is_timeout = false;

    while(1) {
        // Wait for semaphore, timeout time 100ms

        rtos_sema_take(fan_speed_sema, 100);
        
        // Atomic operations to obtain data to minimize lock time

        fg.isr_lock = true;
        pulse_cnt = fg.pulse_cnt;
        total_time_us = fg.total_accumulated_time;
        is_timeout = !fg.timeout_active && (pulse_cnt == 0);
        
        // Reset only when the full cycle or timeout

        if (pulse_cnt >= FAN_FG_PULSE_PER_CYCLE || is_timeout) {
            fg.pulse_cnt = 0;
            fg.total_accumulated_time = 0;
            if (is_timeout) {
                fg.is_first_edge = true;
            }
        }
        fg.isr_lock = false;
        
        // Update speed gear

        if(fan_speed_runtime.auto_mode) {
            fan_speed_runtime.real_speed = fan_speed_runtime.auto_speed;
        } else {
            fan_speed_runtime.real_speed = fan_speed_runtime.speed;
        }
        
        // Te mode processing

        if(fan_speed_runtime.te_mode_active) {
            fan_speed_runtime.target_rpm = fan_speed_runtime.te_rpm;
        } else {
            if(fan_speed_runtime.real_speed < table_size) {
                fan_speed_runtime.target_rpm = rpm_table[fan_speed_runtime.real_speed];
            }
        }
        
        // Calculate the speed

        if(total_time_us == 0 || pulse_cnt == 0) {
            fan_speed_runtime.realtime_rpm = 0;
        } else {
            // RPM = (Pulse Number /Pulse Number per Revolution) *(60 *10000000 μs/min) /Total Time Microseconds

            fan_speed_runtime.realtime_rpm = 
                (pulse_cnt * 60 * 1000000) / (FAN_FG_PULSE_PER_CYCLE * total_time_us);
        }
        
        // Filtering

        fan_speed_runtime.filtered_rpm = fan_rpm_median_filter(fan_speed_runtime.realtime_rpm);
        
        // Pid control calculation

        int32_t pid_output = pid_iterate(&fan_speed_runtime.pcb, 
                                        fan_speed_runtime.target_rpm, 
                                        fan_speed_runtime.filtered_rpm);
        
        if (is_timeout || total_time_us == 0 || pulse_cnt == 0) {
            fan_speed_runtime.realtime_rpm = 0;
        } else if (pulse_cnt >= FAN_FG_PULSE_PER_CYCLE) {
            fan_speed_runtime.realtime_rpm = 
                (pulse_cnt * 60 * 1000000) / (FAN_FG_PULSE_PER_CYCLE * total_time_us);
        }                               
        
        fan_speed_runtime.current_duty = PID_OUTPUT_BIAS + pid_output;
        
        // Limit the pwm duty cycle range

        if(fan_speed_runtime.current_duty < 0) {
            fan_speed_runtime.current_duty = 0;
        } else if(fan_speed_runtime.current_duty > FAN_PWM_MAX_DUTY) {
            fan_speed_runtime.current_duty = FAN_PWM_MAX_DUTY;
        }
        
        // Set the pwm output

        float duty_ratio = 1.0f - (float)fan_speed_runtime.current_duty / FAN_PWM_MAX_DUTY;
        pwmout_write(&fan_pwm, duty_ratio);
        
        printf("Target: %d RPM, Current: %d RPM, Duty: %d\r\n", 
               fan_speed_runtime.target_rpm, 
               fan_speed_runtime.filtered_rpm, 
               fan_speed_runtime.current_duty);
    }
}

//======================================== External interface function =====================================


void fan_speed_te_set(int rpm)
{
    fan_speed_runtime.te_mode_active = true;
    fan_speed_runtime.te_rpm = rpm;
}

void fan_speed_set_auto_mode(bool enable)
{
    fan_speed_runtime.auto_mode = enable;
}

void fan_speed_set_speed(int speed, bool auto_mode)
{
    if(speed < 0 || speed >= table_size) {
        printf("Invalid speed index: %d\r\n", speed);
        return;
    }

    if(auto_mode) {
        fan_speed_runtime.auto_speed = speed;
    } else {
        fan_speed_runtime.speed = speed;
    }
}

int fan_speed_get_real_speed(void)
{
    return fan_speed_runtime.real_speed;
}

int fan_speed_get_rpm(void)
{
    return fan_speed_runtime.filtered_rpm;
}

int fan_speed_get_fg_pps(void)
{
    return fan_speed_runtime.realtime_rpm * FAN_FG_PULSE_PER_CYCLE / 60;
}

int fan_speed_get_current_duty(void)
{
    return fan_speed_runtime.current_duty;
}

//========================================= Initialization function ======================================


void fan_speed_controller_init(const int *table, int size)
{
    if(table == NULL || size <= 0) {
        printf("Invalid RPM table\r\n");
        return;
    }

    rpm_table = table;
    table_size = size;

    // Initialize runtime parameters

    memset(&fan_speed_runtime, 0, sizeof(fan_speed_runtime));
    fan_speed_runtime.speed = 1;
    fan_speed_runtime.auto_speed = 1;
    
    memset(&fg, 0, sizeof(fg));
    fg.is_first_edge = true;
    fg.last_pulse_interval = 0xFFFFFFFF;

    // Initialize pwm output

    fan_pwm.pwm_idx = 0;  // Using Channel 0

    fan_pwm.period = 0;
    pwmout_init(&fan_pwm, FAN_PWM_PIN);
    pwmout_period_us(&fan_pwm, 1000000 / FAN_PWM_FREQ); // Set the pwm cycle

    pwmout_write(&fan_pwm, 1.0); // The initial duty cycle is 0


    // Initialize fg signal capture

    gpio_irq_init(&fan_fg_irq, FAN_FG_PIN, fan_fg_isr_handler, 0);
    gpio_irq_set(&fan_fg_irq, IRQ_RISE, 1); //Rising edge trigger

    gpio_irq_pull_ctrl(&fan_fg_irq, PullNone);
    gpio_irq_enable(&fan_fg_irq);

    // Initialize the timeout timer

    gtimer_init(&timeout_timer, TIMER4);

    // Initialize the pid controller

    pid_control_block_init(&fan_speed_runtime.pcb, PID_KP, PID_KI, PID_KD, 
                          PID_OUTPUT_MAX, PID_OUTPUT_MIN);

    // Create semaphore

    if(rtos_sema_create_binary(&fan_speed_sema) != RTK_SUCCESS) {
        printf("Failed to create fan speed semaphore\r\n");
        return;
    }

    // Create control tasks

    if(rtos_task_create(&fan_speed_task_handle, "FanSpeedCtrl", 
                       fan_speed_control_task, NULL, 2048, 4) != RTK_SUCCESS) {
        printf("Failed to create fan speed control task\r\n");
    } else {
        printf("Fan speed control task created successfully\r\n");
    }
}

//================================================================================


// Rpm example

static const int fan_rpm_table[] = {
    0,     // Gear 0: Stop

    500,  // Gear 1: 1000 RPM

    700,  // Gear 2: 1500 RPM

    1200,  // Gear 3: 2000 RPM

    1500,  // Gear 4: 2500 RPM

    2000,  // Gear 5: 3000 RPM

};

void fan_controller_example(void)
{
    // Initialize the fan controller

    fan_speed_controller_init(fan_rpm_table, sizeof(fan_rpm_table)/sizeof(fan_rpm_table[0]));

    // Set to manual mode, gear 2

    fan_speed_set_auto_mode(false);
    fan_speed_set_speed(0, false);
    
    // Or set TE mode and directly specify the speed
     //fan_speed_te_set(1800);

    
    printf("Fan controller initialized\r\n");
}

void test_pwm_output(void)
{
    pwmout_t test_pwm;
    test_pwm.pwm_idx = 3;
    test_pwm.period = 0;
    
    pwmout_init(&test_pwm, _PB_30);
    pwmout_period_us(&test_pwm, 250); // 1ms cycle

    pwmout_write(&test_pwm, 0.5);      // 50% duty cycle

    
    printf("PWM test output initialized\r\n");
}