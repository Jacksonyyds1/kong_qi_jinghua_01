#include "step_motor.h"
#include "gpio_api.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "platform_autoconf.h"

// ---Definition of stepper motor structure ---

typedef struct {
    Motor_State_t state;
    Motor_Running_Type_t running_type;
    
    bool motor_break;
    
    uint8_t accelerate_rate;
    uint16_t accelerate_step;
    Motor_Direction_t current_direction;
    Motor_Direction_t target_direction;

    int position;
    int target_position;

    uint16_t current_pps;
    uint16_t target_pps;
} stepper_motor_t;

static QueueHandle_t encoder_sample_queue = NULL;

// ---Global variables ---

static stepper_motor_t stepper_motor[MOTOR_COUNT] = {
    {
        Motor_State_Stop, Motor_Running_Type_Positioning, 
        false, 
        100, 0, Motor_Direction_Stop, Motor_Direction_Stop,
        0, 0, 
        0, 0
    }, // Motor neck

    {
        Motor_State_Stop, Motor_Running_Type_Positioning, 
        false, 
        100, 0, Motor_Direction_Stop, Motor_Direction_Stop,
        0, 0, 
        0, 0
    }, // Motor base

};

// Gpio object and rim configuration structure

static gpio_t motor_gpio[MOTOR_COUNT][4];  // 4 gpio pins per motor

static RTIM_TimeBaseInitTypeDef motor_rtim_config[MOTOR_COUNT];  // RIM configuration for each motor


// Unipolar stepper motor step (A+ B+ A-B-)

static const uint8_t unipolar_step_sequence[8] = {
    0b1000,  // Step 0

    0b1100,  // Step 1

    0b0100,  // Step 2

    0b0110,  // Step 3

    0b0010,  // Step 4

    0b0011,  // Step 5

    0b0001,  // Step 6

    0b1001   // Step 7

};

// ---Static function declaration ---

static void stepper_motor_start_timer(uint8_t index);
static void stepper_motor_stop_timer(uint8_t index);
static void set_stepper_motor_output(uint8_t index, int position, bool motor_break);
static void stepper_motor_position_handler(stepper_motor_t *motor);
static void stepper_motor_direction_handler(stepper_motor_t *motor);
static void stepper_motor_driver(uint8_t index);
static uint16_t stepper_motor_speed_handler(uint16_t current_pps, uint16_t target_pps, uint8_t accelerate_rate);
static void stepper_motor_update_timer_period(uint8_t index);

// Timer callback function

static uint32_t timer_neck_handler(void *id);
static uint32_t timer_base_handler(void *id);

// ---GPIO Initialization ---

void stepper_motor_gpio_init(void)
{
    // First configure the pin as gpio function and cancel the spi function

    printf("GPIO init: Configuring pins as GPIO...\n");

    // MOTOR_BASE pin

    Pinmux_Config(MOTOR_BASE_A_PLUS, PINMUX_FUNCTION_GPIO);
    Pinmux_Config(MOTOR_BASE_B_PLUS, PINMUX_FUNCTION_GPIO);
    Pinmux_Config(MOTOR_BASE_A_MINUS, PINMUX_FUNCTION_GPIO);
    Pinmux_Config(MOTOR_BASE_B_MINUS, PINMUX_FUNCTION_GPIO);

    printf("GPIO init: Pins configured as GPIO\n");

    // MOTOR_BASE GPIO Initialization

    gpio_init(&motor_gpio[MOTOR_BASE][0], MOTOR_BASE_A_PLUS);
    gpio_init(&motor_gpio[MOTOR_BASE][1], MOTOR_BASE_B_PLUS);
    gpio_init(&motor_gpio[MOTOR_BASE][2], MOTOR_BASE_A_MINUS);
    gpio_init(&motor_gpio[MOTOR_BASE][3], MOTOR_BASE_B_MINUS);
    
    for(int i = 0; i < 4; i++) {
        gpio_dir(&motor_gpio[MOTOR_BASE][i], PIN_OUTPUT);
        gpio_mode(&motor_gpio[MOTOR_BASE][i], PullNone);
        gpio_write(&motor_gpio[MOTOR_BASE][i], 0);
    }
    
    // If MOTOR_NECK is required, uncomment the following code
    /*
    // MOTOR_NECK pin
    Pinmux_Config(MOTOR_NECK_A_PLUS, PINMUX_FUNCTION_GPIO);
    Pinmux_Config(MOTOR_NECK_B_PLUS, PINMUX_FUNCTION_GPIO);
    Pinmux_Config(MOTOR_NECK_A_MINUS, PINMUX_FUNCTION_GPIO);
    Pinmux_Config(MOTOR_NECK_B_MINUS, PINMUX_FUNCTION_GPIO);

    // MOTOR_NECK GPIO Initialization
    gpio_init(&motor_gpio[MOTOR_NECK][0], MOTOR_NECK_A_PLUS);
    gpio_init(&motor_gpio[MOTOR_NECK][1], MOTOR_NECK_B_PLUS);
    gpio_init(&motor_gpio[MOTOR_NECK][2], MOTOR_NECK_A_MINUS);
    gpio_init(&motor_gpio[MOTOR_NECK][3], MOTOR_NECK_B_MINUS);

    for(int i = 0; i < 4; i++) {
        gpio_dir(&motor_gpio[MOTOR_NECK][i], PIN_OUTPUT);
        gpio_mode(&motor_gpio[MOTOR_NECK][i], PullNone);
        gpio_write(&motor_gpio[MOTOR_NECK][i], 0);
    }
    */
    
    printf("GPIO init: Completed successfully\n");
}

// ---Timer initialization ---

void stepper_motor_timer_init(void)
{
    printf("Timer init: Enabling timer clocks...\n");
    
    // Enable the timer clock

    RCC_PeriphClockCmd(APBPeriph_TIMx[MOTOR_TIMER_NECK], APBPeriph_TIMx_CLOCK[MOTOR_TIMER_NECK], ENABLE);
    RCC_PeriphClockCmd(APBPeriph_TIMx[MOTOR_TIMER_BASE], APBPeriph_TIMx_CLOCK[MOTOR_TIMER_BASE], ENABLE);
    
    // Initialize the tim configuration structure but not start the timer

    RTIM_TimeBaseStructInit(&motor_rtim_config[MOTOR_NECK]);
    motor_rtim_config[MOTOR_NECK].TIM_Idx = MOTOR_TIMER_NECK;
    
    RTIM_TimeBaseStructInit(&motor_rtim_config[MOTOR_BASE]);
    motor_rtim_config[MOTOR_BASE].TIM_Idx = MOTOR_TIMER_BASE;
    
    printf("Timer init: RTIM configurations initialized\n");
}

// ---Dynamic update timer cycle ---

static void stepper_motor_update_timer_period(uint8_t index)
{
    if(index >= MOTOR_COUNT) return;
    
    // New cycle calculation logic
    // Current_pps range: 100-600 (corresponding to frequency values one by one)
    // Frequency range: 100Hz -600Hz

    uint32_t period_us;
    
    if(stepper_motor[index].current_pps == 0) {
        // When the speed is 0, the maximum period of use (lowest frequency)

        period_us = 100000; // 100ms = 10Hz (stop state)

    } else if(stepper_motor[index].current_pps < 100) {
        // If the speed is less than 100, set to the minimum operating frequency of 100 hz

        period_us = (uint32_t)(1000000.0f / 100.0f); // 10000μs = 100Hz

    } else if(stepper_motor[index].current_pps > 1000) {
        // If the speed is greater than 1000, the maximum operating frequency is 1000 hz

        period_us = (uint32_t)(1000000.0f / 30000.0f); // 1000μs = 1000Hz

    } else {
        // The speed value is used directly as the frequency value
        // speed = frequency (100-600)

        uint32_t target_frequency = stepper_motor[index].current_pps;
        
        // Convert to cycle (microseconds)

        period_us = (uint32_t)(1000000.0f / target_frequency);
    }
    
    // Safety range inspection (corresponding to 600 hz to 100 hz)

    if(period_us < 33) period_us = 33;     // Maximum 600 hz

    if(period_us > 10000) period_us = 10000;   // Minimum 100 hz

    
    // Calculate the RTIM period value (32.768kHz clock, period = 30.517μs)

    uint32_t rtim_period = (uint32_t)((float)period_us / 1000000.0f * 32768.0f) - 1;
    
    // Ensure that the RTIM cycle is within the valid range
    // Corresponding to 600Hz: 1667μs -> 54 ticks
    // Corresponding to 100Hz: 10000μs -> 327 ticks

    if(rtim_period < 1) rtim_period = 1;     // Corresponding to 600 hz

    if(rtim_period > 327) rtim_period = 327;   // Corresponding to 100 hz

    
    // If the cycle changes, reconfigure the timer

    if(rtim_period != motor_rtim_config[index].TIM_Period) {
        motor_rtim_config[index].TIM_Period = rtim_period;
        
        // Stop timer

        stepper_motor_stop_timer(index);
        
        // Restart the timer (if the motor does not stop)

        if(stepper_motor[index].state != Motor_State_Stop || 
           stepper_motor[index].current_pps > 0) {
            stepper_motor_start_timer(index);
        }
    }
}

// ---Timer start function ---

static void stepper_motor_start_timer(uint8_t index)
{
    if(index >= MOTOR_COUNT) return;
    
    // Use the same periodic calculation logic as the update function

    uint32_t period_us;
    
    if(stepper_motor[index].current_pps == 0) {
        period_us = 100000; // 100ms = 10Hz

    } else {
        // Improved mapping algorithm: speed 1-1000 Map to frequency 20Hz-2000Hz

        float speed_normalized = (float)stepper_motor[index].current_pps ;
        float target_frequency =  speed_normalized;
        period_us = (uint32_t)(1000000.0f / target_frequency);
        
    // Safety range inspection (corresponding to 600 hz to 100 hz)

    if(period_us < 33) period_us = 33;     // Maximum 600 hz

    if(period_us > 10000) period_us = 10000;   // Minimum 100 hz

    }
    
    // Calculate RTIM period value (32.768kHz clock)

    uint32_t rtim_period = (uint32_t)((float)period_us / 1000000.0f * 32768.0f) - 1;
    
    // Ensure that the RTIM cycle is within the valid range
    // Corresponding to 600Hz: 1667μs -> 54 ticks
    // Corresponding to 100Hz: 10000μs -> 327 ticks

    if(rtim_period < 1) rtim_period = 1;     // Corresponding to 600 hz

    if(rtim_period > 327) rtim_period = 327;   // Corresponding to 100 hz

    
    // Update configuration

    motor_rtim_config[index].TIM_Period = rtim_period;
    
    // Select the corresponding timer and callback function according to the motor index

    if(index == MOTOR_NECK) {
        RTIM_TimeBaseInit(TIMx[MOTOR_TIMER_NECK], &motor_rtim_config[MOTOR_NECK], 
                         TIMx_irq[MOTOR_TIMER_NECK], timer_neck_handler, 
                         (u32)&motor_rtim_config[MOTOR_NECK]);
        RTIM_INTConfig(TIMx[MOTOR_TIMER_NECK], TIM_IT_Update, ENABLE);
        RTIM_Cmd(TIMx[MOTOR_TIMER_NECK], ENABLE);
    } else if(index == MOTOR_BASE) {
        RTIM_TimeBaseInit(TIMx[MOTOR_TIMER_BASE], &motor_rtim_config[MOTOR_BASE], 
                         TIMx_irq[MOTOR_TIMER_BASE], timer_base_handler, 
                         (u32)&motor_rtim_config[MOTOR_BASE]);
        RTIM_INTConfig(TIMx[MOTOR_TIMER_BASE], TIM_IT_Update, ENABLE);
        RTIM_Cmd(TIMx[MOTOR_TIMER_BASE], ENABLE);
    }
}

// ---Timer stop function ---

static void stepper_motor_stop_timer(uint8_t index)
{
    if(index >= MOTOR_COUNT) return;
    
    if(index == MOTOR_NECK) {
        RTIM_Cmd(TIMx[MOTOR_TIMER_NECK], DISABLE);
        RTIM_INTConfig(TIMx[MOTOR_TIMER_NECK], TIM_IT_Update, DISABLE);
    } else if(index == MOTOR_BASE) {
        RTIM_Cmd(TIMx[MOTOR_TIMER_BASE], DISABLE);
        RTIM_INTConfig(TIMx[MOTOR_TIMER_BASE], TIM_IT_Update, DISABLE);
    }
}

// ---Set stepper motor output ---

static void set_stepper_motor_output(uint8_t index, int position, bool motor_break)
{
    if(index >= MOTOR_COUNT) return;
    
    uint8_t step_pattern = unipolar_step_sequence[position & 0x07];
    
    if(motor_break) {
        // Output step sequence

        gpio_write(&motor_gpio[index][0], (step_pattern & 0x08) ? 1 : 0); // A+

        gpio_write(&motor_gpio[index][1], (step_pattern & 0x04) ? 1 : 0); // B+

        gpio_write(&motor_gpio[index][2], (step_pattern & 0x02) ? 1 : 0); // A

        gpio_write(&motor_gpio[index][3], (step_pattern & 0x01) ? 1 : 0); // B

    } else {
        // Release motor (all pins output 0)

        for(int i = 0; i < 4; i++) {
            gpio_write(&motor_gpio[index][i], 0);
        }
    }
}

// ---Position control processing ---

static void stepper_motor_position_handler(stepper_motor_t *motor)
{
    uint16_t target_pps = 0;
    switch(motor->state)
    {
    case Motor_State_Stop:
        if(motor->position != motor->target_position)
        {
            motor->state = Motor_State_Starting;
            motor->accelerate_step = 0;
            motor->current_pps = 0;
        }
        break;

    case Motor_State_Starting:
        if(motor->position < motor->target_position)
        {
            motor->position++;
            motor->state = Motor_State_Forward;
            motor->current_direction = Motor_Direction_Forward;
        }
        else if(motor->position > motor->target_position)
        {
            motor->position--;
            motor->state = Motor_State_Backward;
            motor->current_direction = Motor_Direction_Backward;
        }

        target_pps = motor->target_pps;
        break;

    case Motor_State_Forward:
        motor->position++;
        if (motor->position < motor->target_position)
        {
            if ((motor->target_position - motor->position) <= motor->accelerate_step)
            {
                motor->state = Motor_State_Stopping;
            }
            else
            {
                target_pps = motor->target_pps;
            }
        }
        else
        {
            motor->state = Motor_State_Stopping;
        }
        break;

    case Motor_State_Backward:
        motor->position--;
        if (motor->position > motor->target_position)
        {
            if ((motor->position - motor->target_position) <= motor->accelerate_step)
            {
                motor->state = Motor_State_Stopping;
            }
            else
            {
                target_pps = motor->target_pps;
            }
        }
        else
        {
            motor->state = Motor_State_Stopping;
        }
        break;

    case Motor_State_Stopping:
        if(motor->accelerate_step)
        {
            if(motor->current_direction == Motor_Direction_Forward)
            {
                motor->position++;
            }
            else
            {
                motor->position--;
            }
        }
        else
        {
            motor->state = Motor_State_Stop;
            motor->current_pps = 0;
            motor->accelerate_step = 0;
        }
        break;

    default:
        break;
    }

    if (target_pps > motor->current_pps)        // Accelerate

    {
        motor->accelerate_step++;
        motor->current_pps = stepper_motor_speed_handler(motor->current_pps, target_pps, motor->accelerate_rate);
    }
    else if (target_pps < motor->current_pps)   // Decelerate

    {
        motor->accelerate_step--;
        motor->current_pps = stepper_motor_speed_handler(motor->current_pps, target_pps, motor->accelerate_rate);
    }
}

// ---Direction control processing ---

static void stepper_motor_direction_handler(stepper_motor_t *motor)
{
    uint16_t target_pps = 0;
    switch(motor->target_direction)
    {
    case Motor_Direction_Stop:
        if(motor->current_direction == Motor_Direction_Forward)
        {
            motor->position++;
        }
        else if(motor->current_direction == Motor_Direction_Backward)
        {
            motor->position--;
        }

        if(motor->accelerate_step)
        {
            motor->state = Motor_State_Stopping;
        }
        else
        {
            motor->state = Motor_State_Stop;
            motor->current_direction = Motor_Direction_Stop;
            motor->current_pps = 0;
            motor->accelerate_step = 0;
        }
        break;

    case Motor_Direction_Forward:
        if(motor->current_direction == Motor_Direction_Backward)
        {
            if(motor->accelerate_step == 0)
            {
                motor->current_direction = Motor_Direction_Stop;
                motor->state = Motor_State_Stop;
            }
            else
            {
                motor->state = Motor_State_Stopping;
                motor->position--;
            }
        }
        else
        {
            motor->position++;
            motor->state = Motor_State_Forward;
            motor->current_direction = Motor_Direction_Forward;
            target_pps = motor->target_pps;
        }
        break;
    
    case Motor_Direction_Backward:
        if(motor->current_direction == Motor_Direction_Forward)
        {
            if(motor->accelerate_step == 0)
            {
                motor->current_direction = Motor_Direction_Stop;
                motor->state = Motor_State_Stop;
            }
            else
            {
                motor->state = Motor_State_Stopping;
                motor->position++;
            }
        }
        else
        {
            motor->position--;
            motor->state = Motor_State_Backward;
            motor->current_direction = Motor_Direction_Backward;
            target_pps = motor->target_pps;
        }
        break;
    }

    if (target_pps > motor->current_pps)        // Accelerate

    {
        motor->accelerate_step++;
        motor->current_pps = stepper_motor_speed_handler(motor->current_pps, target_pps, motor->accelerate_rate);
    }
    else if (target_pps < motor->current_pps)   // Decelerate

    {
        motor->accelerate_step--;
        motor->current_pps = stepper_motor_speed_handler(motor->current_pps, target_pps, motor->accelerate_rate);
    }
}

// ---Speed processing function ---

static uint16_t stepper_motor_speed_handler(uint16_t current_pps, uint16_t target_pps, uint8_t accelerate_rate)
{
    if (current_pps < target_pps) // current speed is slower than target

    {
        // Accelerate

        if (target_pps - current_pps <= accelerate_rate) 
        {
            current_pps = target_pps; // Max speed or clamp

        }
        else
        {
            current_pps += accelerate_rate;
        }
    }
    else if (current_pps > target_pps) // current speed is faster than target

    {
        // Decelerate

        if (current_pps - target_pps <= accelerate_rate) 
        {
            current_pps = target_pps; // Min speed or clamp

        }
        else
        {
            current_pps -= accelerate_rate;
        }
    }
    else
    {
        current_pps = target_pps;
    }

    return current_pps;
}

// ---Motor drive function ---

static void stepper_motor_driver(uint8_t index)
{
    if(index >= MOTOR_COUNT) return;
    
    stepper_motor_t *motor = &stepper_motor[index];

    if (motor->running_type == Motor_Running_Type_Positioning) {
        stepper_motor_position_handler(motor);
    } else {
        stepper_motor_direction_handler(motor);
    }

    if (motor->state == Motor_State_Stop) {
        set_stepper_motor_output(index, motor->position, motor->motor_break);
    } else {
        set_stepper_motor_output(index, motor->position, true);
    }
}

// ---Timer callback function ---

static uint32_t timer_neck_handler(void *id)
{
    RTIM_TimeBaseInitTypeDef *rtim_config = (RTIM_TimeBaseInitTypeDef *)id;
    
    // Perform step control

    stepper_motor_driver(MOTOR_NECK);
    
    // Clear the interrupt flag

    RTIM_INTClear(TIMx[rtim_config->TIM_Idx]);
    RTIM_INTClear(TIMx[rtim_config->TIM_Idx]); // Make sure to clear

    
    // Check if the timer needs to be stopped

    if(stepper_motor[MOTOR_NECK].state == Motor_State_Stop &&
       stepper_motor[MOTOR_NECK].current_pps == 0) {
        stepper_motor_stop_timer(MOTOR_NECK);
    } else {
        // Dynamically adjust the timer cycle

        stepper_motor_update_timer_period(MOTOR_NECK);
    }
    
    return 0;
}

static uint32_t timer_base_handler(void *id)
{
    RTIM_TimeBaseInitTypeDef *rtim_config = (RTIM_TimeBaseInitTypeDef *)id;
    
    // Perform step control

    stepper_motor_driver(MOTOR_BASE);
    
    // Clear the interrupt flag

    RTIM_INTClear(TIMx[rtim_config->TIM_Idx]);
    RTIM_INTClear(TIMx[rtim_config->TIM_Idx]); // Make sure to clear

    
    // Check if the timer needs to be stopped

    if(stepper_motor[MOTOR_BASE].state == Motor_State_Stop &&
       stepper_motor[MOTOR_BASE].current_pps == 0) {
        stepper_motor_stop_timer(MOTOR_BASE);
    } else {
        // Dynamically adjust the timer cycle

        stepper_motor_update_timer_period(MOTOR_BASE);
    }
    
    return 0;
}

// ---Public API function implementation ---


void stepper_motor_init(void)
{
    // Initialize gpio

    stepper_motor_gpio_init();
    
    // Initialize the timer

    stepper_motor_timer_init();
    
    printf("Stepper motor system initialized on RTL8721DCM with RTIM\n");
}

Motor_State_t stepper_motor_get_state(uint8_t index)
{
    if(index >= MOTOR_COUNT) return Motor_State_Stop;
    return stepper_motor[index].state;
}

Motor_Running_Type_t stepper_motor_get_running_type(uint8_t index)
{
    if(index >= MOTOR_COUNT) return Motor_Running_Type_Positioning;
    return stepper_motor[index].running_type;
}

void stepper_motor_set_position(uint8_t index, int position)
{
    if(index >= MOTOR_COUNT) return;
    
    stepper_motor[index].position = position;
    stepper_motor[index].target_position = position;
    stepper_motor[index].state = Motor_State_Stop;
    
    stepper_motor_stop_timer(index);
}

int stepper_motor_get_position(uint8_t index)
{
    if(index >= MOTOR_COUNT) return 0;
    return stepper_motor[index].position;
}

void stepper_motor_set_target_position(uint8_t index, int target_position)
{
    if(index >= MOTOR_COUNT) return;
    
    stepper_motor[index].target_position = target_position;
    stepper_motor[index].running_type = Motor_Running_Type_Positioning;
    
    if(target_position != stepper_motor[index].position) {
        stepper_motor_start_timer(index);
    }
}

void stepper_motor_stop(uint8_t index, bool motor_break, bool emergency)
{
    if(index >= MOTOR_COUNT) return;
    
    stepper_motor[index].motor_break = motor_break;

    if(emergency) {
        stepper_motor[index].current_pps = 0;
        stepper_motor[index].accelerate_step = 0;
        stepper_motor[index].state = Motor_State_Stop;
        stepper_motor[index].target_direction = Motor_Direction_Stop;
        stepper_motor_stop_timer(index);
    } else {
        stepper_motor[index].state = Motor_State_Stopping;
        stepper_motor[index].accelerate_step = 0;
        stepper_motor[index].target_direction = Motor_Direction_Stop;
    }
}

void stepper_motor_set_direction(uint8_t index, Motor_Direction_t target_direction, uint16_t target_pps)
{
    if(index >= MOTOR_COUNT) return;
    
    stepper_motor[index].running_type = Motor_Running_Type_Direction;
    stepper_motor[index].target_direction = target_direction;
    stepper_motor[index].target_pps = target_pps;
    
    if(target_direction != Motor_Direction_Stop) {
        stepper_motor_start_timer(index);
    }
}

void stepper_motor_set_speed_profile(uint8_t index, uint16_t target_pps, uint8_t accel_rate)
{
    if(index >= MOTOR_COUNT) return;
    
    stepper_motor[index].target_pps = target_pps;
    stepper_motor[index].accelerate_rate = accel_rate;
}

void stepper_motor_set_sync_target(int nozzle_target, int base_target, uint16_t speed)
{
    stepper_motor_set_target_position(MOTOR_NECK, nozzle_target);
    stepper_motor_set_target_position(MOTOR_BASE, base_target);
    
    // Set the same speed configuration

    for(int i = 0; i < MOTOR_COUNT; i++) {
        stepper_motor[i].target_pps = speed;
    }
}

bool stepper_motor_is_sync_complete(void)
{
    for(int i = 0; i < MOTOR_COUNT; i++) {
        if(stepper_motor[i].position != stepper_motor[i].target_position) {
            return false;
        }
    }
    return true;
}

bool stepper_motor_all_stopped(void)
{
    for(int i = 0; i < MOTOR_COUNT; i++) {
        if(stepper_motor[i].state != Motor_State_Stop) {
            return false;
        }
    }
    return true;
}

void stepper_motor_set_speed(uint8_t index, uint16_t target_pps, bool immediate)
{
    if(index < MOTOR_COUNT) {
        stepper_motor[index].target_pps = target_pps;
        if(immediate) {
            stepper_motor[index].current_pps = target_pps;
            stepper_motor[index].accelerate_step = stepper_motor_calc_accel_step(index);
        }
    }
}

void stepper_motor_set_acceleration_rate(uint8_t index, uint8_t accel_rate)
{
    if(index < MOTOR_COUNT) {
        stepper_motor[index].accelerate_rate = accel_rate;
        stepper_motor[index].accelerate_step = stepper_motor_calc_accel_step(index);
    }
}

uint16_t stepper_motor_get_current_speed(uint8_t index)
{
    if(index < MOTOR_COUNT) {
        return stepper_motor[index].current_pps;
    }
    return 0;
}

uint16_t stepper_motor_calc_accel_step(uint8_t index)
{
    if(stepper_motor[index].current_pps == 0) {
        return 0; // No acceleration

    } else if(stepper_motor[index].current_pps <= MOTOR_MIN_PPS) {
        return 1; // Minimum speed

    } else {
        return (stepper_motor[index].current_pps - MOTOR_MIN_PPS + stepper_motor[index].accelerate_rate - 1) / stepper_motor[index].accelerate_rate + 1;
    }
}

// ---Encoder data acquisition function implementation ---

bool stepper_motor_get_encoder_data(encoder_sampled_data_t *data, int timeout)
{
    if(encoder_sample_queue == NULL || data == NULL) {
        return false; // No queue initialized or invalid parameter

    }

    // Wait for data to be available in the queue

    BaseType_t result = xQueueReceive(encoder_sample_queue, data, timeout);
    return (result == pdTRUE);
}

/*********************************************************************** */
void stepper_motor_move(uint8_t index, Motor_Direction_t target_direction, uint16_t target_pps, bool immediate)
{
    if(target_direction == Motor_Direction_Stop)
    {
        stepper_motor_stop(index, false, immediate);
    }
    else if(immediate)
    {
        stepper_motor[index].target_pps = target_pps;
        stepper_motor[index].current_pps = target_pps;
        stepper_motor[index].target_direction = target_direction;
        stepper_motor[index].current_direction = target_direction;
        stepper_motor[index].accelerate_step = stepper_motor_calc_accel_step(index);
        stepper_motor[index].state = (target_direction == Motor_Direction_Forward) ? Motor_State_Forward : Motor_State_Backward;
    }
    else
    {
        stepper_motor[index].target_pps = target_pps;
        stepper_motor[index].target_direction = target_direction;
        
        if(stepper_motor[index].state == Motor_State_Stop)
        {
            stepper_motor[index].accelerate_step = 0;
            stepper_motor[index].state = Motor_State_Starting;
        }
    }
}
