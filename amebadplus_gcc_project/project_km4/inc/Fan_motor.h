#ifndef __FAN_MOTOR_H
#define __FAN_MOTOR_H

#include <stdint.h>
#include <stdbool.h>

// Fan configuration parameters

#define FAN_FG_PULSE_PER_CYCLE  12    // Number of pulses per revolution

#define FAN_PWM_FREQ           4000   // PWM frequency 4kHz

#define FAN_PWM_MAX_DUTY       4000   // Maximum duty cycle

#define PID_OUTPUT_BIAS        800    // Pid output offset

#define PID_KP                 0.05f   // Pid parameters

#define PID_KI                 0.01f
#define PID_KD                 0.08f
#define PID_OUTPUT_MAX         (4000 - PID_OUTPUT_BIAS)
#define PID_OUTPUT_MIN         (0 - PID_OUTPUT_BIAS)

// Gpio and timer configuration

#define FAN_PWM_PIN           _PB_30   // Pwm output pin

#define FAN_FG_PIN            _PB_31    // Fg signal input pin



// Function declaration

void fan_speed_controller_init(const int *table, int size);
void fan_speed_set_auto_mode(bool enable);
void fan_speed_set_speed(int speed, bool auto_mode);
void fan_speed_te_set(int rpm);
int fan_speed_get_real_speed(void);
int fan_speed_get_rpm(void);
int fan_speed_get_fg_pps(void);
int fan_speed_get_current_duty(void);

void fan_controller_example(void);
void test_pwm_output(void);
#endif // Fan motor h