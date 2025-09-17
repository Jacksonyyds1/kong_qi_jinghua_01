/*
 *SEN68 environment sensor AT command header file 
 *File: atcmd_sen68.h
 */

#ifndef __ATCMD_SEN68_H__
#define __ATCMD_SEN68_H__

#include "ameba_soc.h"

// SEN68 AT command operation type

typedef enum {
    SEN68_AT_OP_INIT = 0,           // Initialize the sensor

    SEN68_AT_OP_GET_INFO = 1,       // Obtain device information

    SEN68_AT_OP_START_SAMPLING = 2, // Start sampling

    SEN68_AT_OP_READ_DATA = 3,      // Read data (full test)

    SEN68_AT_OP_READ_SIMPLE = 4,    // Read data (simple mode)

    SEN68_AT_OP_STOP_SAMPLING = 5   // Stop sampling (new)

} sen68_at_operation_t;

// SEN68 Sensor Status

typedef enum {
    SEN68_AT_STATE_UNINITIALIZED = 0,  // Not initialized

    SEN68_AT_STATE_IDLE = 1,           // Idle state

    SEN68_AT_STATE_SAMPLING = 2,       // Sampling

    SEN68_AT_STATE_ERROR = 3           // Error status

} sen68_at_state_t;

// SEN68 AT command error code

typedef enum {
    SEN68_AT_ERR_OK = 0,               // success

    SEN68_AT_ERR_INVALID_PARAM = 1,    // Error parameters

    SEN68_AT_ERR_NOT_INITIALIZED = 2,  // Not initialized

    SEN68_AT_ERR_ALREADY_SAMPLING = 3, // Already sampling

    SEN68_AT_ERR_NOT_SAMPLING = 4,     // Not being sampled

    SEN68_AT_ERR_SENSOR_ERROR = 5      // Sensor error

} sen68_at_error_t;

// Function declaration

void at_sen68_init(void);
void print_sen68_at(void);
void at_sen68(void *arg);


#endif /* Atcmd se n68 h */