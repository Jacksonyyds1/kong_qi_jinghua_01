/*
 *Fan control AT command header file -integrated with Fan_motor.c
 *File: atcmd_fan.h
 */

#ifndef __ATCMD_FAN_H__
#define __ATCMD_FAN_H__

#include "ameba_soc.h"
#include "Fan_motor.h"  // Introduce existing fan control header files


// Fan at command configuration parameters (based on the existing definition of fan motor.h)

#define FAN_MAX_SPEED_LEVEL    5      // Maximum speed gear (0 5, 0 is stopping)

#define FAN_MAX_RPM           2500    // Maximum speed limit


// Fan at command operation type

typedef enum {
    FAN_AT_OP_POWER_OFF = 0,      // Turn off the fan

    FAN_AT_OP_POWER_ON = 1,       // Turn on the fan

    FAN_AT_OP_GET_STATUS = 2,     // Get status

    FAN_AT_OP_SET_LEVEL = 3,      // Set the speed gear

    FAN_AT_OP_SET_RPM = 4,        // Set the target speed

    FAN_AT_OP_SET_AUTO_MODE = 5   // Set automatic mode

} fan_at_operation_t;

// Fan at command status

typedef enum {
    FAN_AT_STATE_OFF = 0,         // Fan off

    FAN_AT_STATE_ON = 1           // Fan on

} fan_at_state_t;

// Fan at command control structure

typedef struct {
    fan_at_state_t state;         // Current switch status

    uint8_t speed_level;          // Current speed gear (0-5)

    bool auto_mode;               // Automatic mode status

    bool te_mode;                 // Te mode (direct speed control) status

    int target_rpm;               // Target speed (te mode)

} fan_at_control_t;

// Function declaration

void at_fan_init(void);
void print_fan_at(void);
void at_fan(void *arg);


#endif /* Atcmd fan */