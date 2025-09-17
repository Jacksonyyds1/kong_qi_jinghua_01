/*
 *Stepper motor control AT command header file -integrated version with step_motor.c
 *File: atcmd_stepper.h
 */

#ifndef __ATCMD_STEPPER_H__
#define __ATCMD_STEPPER_H__

#include "ameba_soc.h"
#include "step_motor.h"  

// Stepper motor at command operation type

typedef enum {
    STEPPER_AT_OP_GET_STATUS = 0,     // Get status

    STEPPER_AT_OP_MOVE = 1,           // Move to position

    STEPPER_AT_OP_DIRECTION = 2,      // Direction control

    STEPPER_AT_OP_STOP = 3,           // Stop the motor

    STEPPER_AT_OP_RESET_POS = 4,      // Reset position

    STEPPER_AT_OP_SYNC_MOVE = 5,      // Synchronous movement

    STEPPER_AT_OP_SET_ACCEL = 6       // Set acceleration

} stepper_at_operation_t;

// Stepper motor at command status

typedef enum {
    STEPPER_AT_STATE_STOPPED = 0,     // Stop status

    STEPPER_AT_STATE_MOVING = 1,      // Move status

    STEPPER_AT_STATE_STOPPING = 2     // Stop status

} stepper_at_state_t;

// Stepper motor at command control structure

typedef struct {
    stepper_at_state_t motor_state[MOTOR_COUNT];  // Motor status

    int position[MOTOR_COUNT];                    // Current location

    int target_position[MOTOR_COUNT];             // Target location

    uint16_t speed[MOTOR_COUNT];                  // Set the speed

    uint8_t accel_rate[MOTOR_COUNT];              // Acceleration rate

} stepper_at_control_t;

// Speed and position limit definition

#define STEPPER_MIN_SPEED       10        // Minimum speed

#define STEPPER_MAX_SPEED       800      // Maximum speed

#define STEPPER_DEFAULT_SPEED   400       // Default speed

#define STEPPER_MIN_ACCEL       1         // Minimum acceleration rate

#define STEPPER_MAX_ACCEL       255       // Maximum acceleration rate

#define STEPPER_DEFAULT_ACCEL   100       // Default acceleration rate


// Location limitations

#define STEPPER_MIN_POSITION    -32768    // Minimum position

#define STEPPER_MAX_POSITION    32767     // Maximum position


// Function declaration

void at_stepper_init(void);
void print_stepper_at(void);
void at_stepper(void *arg);
void at_motor(void *arg);

#endif /* Atcmd stepper h */