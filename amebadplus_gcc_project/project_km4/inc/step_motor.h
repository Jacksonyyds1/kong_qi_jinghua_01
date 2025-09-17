#ifndef __STEPPER_MOTOR_RTL_H__
#define __STEPPER_MOTOR_RTL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "ameba_soc.h"
#include "os_wrapper.h"
#include <stdbool.h>
#include "platform_autoconf.h" 

// ---Stepper motor definition ---

#define MOTOR_TIMER_FREQ    32768       // RTL8721DCM RTIM frequency 32.768kHz (low power timer)

#define MOTOR_MIN_PPS       10          // Minimum pulse frequency

#define STEP_TICKS_MAX      1000        // Maximum step count

#define MOTOR_COUNT         2           // Number of motors


// Motor index definition

#define MOTOR_NECK          0
#define MOTOR_BASE          1

// GPIO pin definition (need to be modified according to actual hardware connection)

#define MOTOR_NECK_A_PLUS     PA_12
#define MOTOR_NECK_B_PLUS     PA_13
#define MOTOR_NECK_A_MINUS    PA_14
#define MOTOR_NECK_B_MINUS    PA_15

#define MOTOR_BASE_A_PLUS       PB_9
#define MOTOR_BASE_B_PLUS       PB_8
#define MOTOR_BASE_A_MINUS      PB_7
#define MOTOR_BASE_B_MINUS      PB_6

// Timer definition -Using RTIM (Real Time Timer)

#define MOTOR_TIMER_NECK        2
#define MOTOR_TIMER_BASE        3

// Rtim related constant definition

#ifndef GTIMER_ONESHOT_US
#define GTIMER_ONESHOT_US       500000  // 500ms default cycle for compatibility

#endif

// ---Enumeration definition ---

typedef enum {
    Motor_State_Stop       = 0,
    Motor_State_Starting   = 1,
    Motor_State_Forward    = 2,
    Motor_State_Backward   = 3,
    Motor_State_Stopping   = 4
} Motor_State_t;

typedef enum {
    Motor_Running_Type_Positioning = 0,
    Motor_Running_Type_Direction   = 1
} Motor_Running_Type_t;

typedef enum {
    Motor_Direction_Forward  = 0,
    Motor_Direction_Backward = 1,
    Motor_Direction_Stop     = 2
} Motor_Direction_t;

typedef struct {
    uint8_t motor_index;
    uint8_t sampled_signal;
    Motor_Direction_t direction;
} encoder_sampled_data_t;

// ---Function declaration ---


// Basic control functions

Motor_State_t stepper_motor_get_state(uint8_t index);
Motor_Running_Type_t stepper_motor_get_running_type(uint8_t index);
int stepper_motor_get_position(uint8_t index);
void stepper_motor_set_target_position(uint8_t index, int position);
void stepper_motor_set_position(uint8_t index, int position);
void stepper_motor_set_direction(uint8_t index, Motor_Direction_t target_direction, uint16_t target_speed);
void stepper_motor_stop(uint8_t index, bool motor_break, bool emergency);

// Configure functions

void stepper_motor_set_speed_profile(uint8_t index, uint16_t target_speed, uint8_t accel_rate);
void stepper_motor_set_speed(uint8_t index, uint16_t target_speed, bool immediate);
void stepper_motor_set_acceleration_rate(uint8_t index, uint8_t accel_rate);

// Status query function

uint16_t stepper_motor_get_current_speed(uint8_t index);
uint16_t stepper_motor_calc_accel_step(uint8_t index);

// Synchronous control function

void stepper_motor_set_sync_target(int nozzle_target, int base_target, uint16_t speed);
bool stepper_motor_is_sync_complete(void);
bool stepper_motor_all_stopped(void);

// Initialize function

void stepper_motor_init(void);
void stepper_motor_gpio_init(void);
void stepper_motor_timer_init(void);

// Encoder data acquisition function

bool stepper_motor_get_encoder_data(encoder_sampled_data_t *data, int timeout);

void stepper_motor_move(uint8_t index, Motor_Direction_t target_direction, uint16_t target_pps, bool immediate);

#ifdef __cplusplus
}
#endif

#endif /* Stepper motor rtl h */