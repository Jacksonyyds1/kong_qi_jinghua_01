/*
 *SEN68 Environmental Sensor AT Command Implementation -Improved Version
 *File: atcmd_sen68.c
 */
#include <stdlib.h>
#include <string.h>
#include "atcmd_service.h"
#include "atcmd_sen68.h"
#include "sen68.h"

static const char *const TAG = "AT-SEN68";

// Se n68 sensor control status

static sen68_at_state_t sen68_at_state = SEN68_AT_STATE_UNINITIALIZED;

// Status string mapping (for debug output)

static const char *state_strings[] = {
    "UNINITIALIZED",
    "IDLE", 
    "SAMPLING",
    "ERROR"
};

/**
 *Get the status string
 */
static const char *get_state_string(sen68_at_state_t state)
{
    if (state < sizeof(state_strings)/sizeof(state_strings[0])) {
        return state_strings[state];
    }
    return "UNKNOWN";
}

/**
 *AT+SEN68 command help information
 */
static void sen68_at_help(void)
{
    RTK_LOGI(TAG, "\r\n");
    RTK_LOGI(TAG, "AT+SEN68=<operation>[,<param1>]\r\n");
    RTK_LOGI(TAG, "\t<operation>:\r\n");
    RTK_LOGI(TAG, "\t\t0 = INIT                   # Initialize sensor\r\n");
    RTK_LOGI(TAG, "\t\t1 = GET_INFO               # Get device info\r\n");
    RTK_LOGI(TAG, "\t\t2 = START_SAMPLING         # Start sampling\r\n");
    RTK_LOGI(TAG, "\t\t3 = READ_DATA              # Read data (full test)\r\n");
    RTK_LOGI(TAG, "\t\t4 = READ_SIMPLE            # Read data simple\r\n");
    RTK_LOGI(TAG, "\t\t5 = STOP_SAMPLING          # Stop sampling\r\n");
    RTK_LOGI(TAG, "\t<param1>:\r\n");
    RTK_LOGI(TAG, "\t\tformat: 0=simple, 1=detailed (for READ_SIMPLE)\r\n");
    RTK_LOGI(TAG, "Examples:\r\n");
    RTK_LOGI(TAG, "\tAT+SEN68=0              # Initialize sensor\r\n");
    RTK_LOGI(TAG, "\tAT+SEN68=1              # Get device info\r\n");
    RTK_LOGI(TAG, "\tAT+SEN68=2              # Start sampling\r\n");
    RTK_LOGI(TAG, "\tAT+SEN68=3              # Read data (complete test)\r\n");
    RTK_LOGI(TAG, "\tAT+SEN68=4              # Read data simple\r\n");
    RTK_LOGI(TAG, "\tAT+SEN68=5              # Stop sampling\r\n");
    RTK_LOGI(TAG, "Current state: %s\r\n", get_state_string(sen68_at_state));
}


/**
 *AT+SEN68 command processing function
 */
void at_sen68(void *arg)
{
    int argc = 0;
    char *argv[MAX_ARGC] = {0};
    int operation = -1;
    sen68_at_error_t error_no = SEN68_AT_ERR_OK;
    int result = 0;
    
    if (arg == NULL) {
        RTK_LOGW(TAG, "Missing parameters\r\n");
        error_no = SEN68_AT_ERR_INVALID_PARAM;
        goto end;
    }
    
    // Analyze parameters

    argc = parse_param(arg, argv);
    if (argc < 2 || argc > 3) {
        RTK_LOGW(TAG, "Invalid parameter count: %d\r\n", argc);
        error_no = SEN68_AT_ERR_INVALID_PARAM;
        goto end;
    }
    
    // Get the operation type

    if (strlen(argv[1]) == 0) {
        RTK_LOGW(TAG, "Missing operation parameter\r\n");
        error_no = SEN68_AT_ERR_INVALID_PARAM;
        goto end;
    }
    operation = atoi(argv[1]);
    

    
    RTK_LOGI(TAG, "Operation: %d, State: %s\r\n", operation, get_state_string(sen68_at_state));
    
  
    
    // Perform the corresponding operation

    switch (operation) {
    case SEN68_AT_OP_INIT:
        at_printf("Initializing SEN68 sensor...\r\n");
        
        // Calling the initialization function

        result = sen68_test();
        if (result == 0) {
            sen68_at_state = SEN68_AT_STATE_IDLE;
            at_printf("SEN68 initialization successful\r\n");
            RTK_LOGI(TAG, "SEN68 initialization completed successfully\r\n");
        } else {
            sen68_at_state = SEN68_AT_STATE_ERROR;
            at_printf("SEN68 initialization failed (error: %d)\r\n", result);
            RTK_LOGE(TAG, "SEN68 initialization failed with error: %d\r\n", result);
            error_no = SEN68_AT_ERR_SENSOR_ERROR;
        }
        break;
        
    case SEN68_AT_OP_GET_INFO:
        at_printf("Getting SEN68 device information...\r\n");
        result = sen68_test_product_info();
        if (result != 0) {
            at_printf("Failed to get device info (error: %d)\r\n", result);
            error_no = SEN68_AT_ERR_SENSOR_ERROR;
        }
        break;
        
    case SEN68_AT_OP_START_SAMPLING:
        if (sen68_at_state == SEN68_AT_STATE_UNINITIALIZED) {
            RTK_LOGW(TAG, "Sensor not initialized\r\n");
            at_printf("Error: Sensor not initialized. Please run AT+SEN68=0 first\r\n");
            error_no = SEN68_AT_ERR_NOT_INITIALIZED;
            break;
        }
        if (sen68_at_state == SEN68_AT_STATE_SAMPLING) {
            RTK_LOGW(TAG, "Already sampling\r\n");
            at_printf("Warning: Sensor is already sampling\r\n");
            error_no = SEN68_AT_ERR_ALREADY_SAMPLING;
            break;
        }
        
        at_printf("Starting SEN68 sampling...\r\n");
        result = sen68_start_sampling();
        if (result == 0) {
            sen68_at_state = SEN68_AT_STATE_SAMPLING;
            at_printf("SEN68 sampling started successfully\r\n");
        } else {
            at_printf("Failed to start sampling (error: %d)\r\n", result);
            error_no = SEN68_AT_ERR_SENSOR_ERROR;
        }
        break;
        
    case SEN68_AT_OP_READ_DATA:
        if (sen68_at_state == SEN68_AT_STATE_UNINITIALIZED) {
            RTK_LOGW(TAG, "Sensor not initialized\r\n");
            at_printf("Error: Sensor not initialized. Please run AT+SEN68=0 first\r\n");
            error_no = SEN68_AT_ERR_NOT_INITIALIZED;
            break;
        }
        
        at_printf("Reading SEN68 data (complete test with multiple attempts)...\r\n");
        result = sampleing_sen68_data();
        if (result != 0) {
            at_printf("Failed to read data (error: %d)\r\n", result);
            error_no = SEN68_AT_ERR_SENSOR_ERROR;
        }
        break;
        
    case SEN68_AT_OP_READ_SIMPLE:
        if (sen68_at_state == SEN68_AT_STATE_UNINITIALIZED) {
            RTK_LOGW(TAG, "Sensor not initialized\r\n");
            at_printf("Error: Sensor not initialized. Please run AT+SEN68=0 first\r\n");
            error_no = SEN68_AT_ERR_NOT_INITIALIZED;
            break;
        }
        
        at_printf("Reading SEN68 data (simple mode)...\r\n");
        result = sen68_read_data_simple();
        if (result != 0) {
            at_printf("Failed to read simple data (error: %d)\r\n", result);
            error_no = SEN68_AT_ERR_SENSOR_ERROR;
        }
        break;
        
    case SEN68_AT_OP_STOP_SAMPLING:
        if (sen68_at_state == SEN68_AT_STATE_UNINITIALIZED) {
            RTK_LOGW(TAG, "Sensor not initialized\r\n");
            at_printf("Error: Sensor not initialized\r\n");
            error_no = SEN68_AT_ERR_NOT_INITIALIZED;
            break;
        }
        if (sen68_at_state != SEN68_AT_STATE_SAMPLING) {
            RTK_LOGW(TAG, "Not currently sampling\r\n");
            at_printf("Warning: Sensor is not currently sampling\r\n");
            error_no = SEN68_AT_ERR_NOT_SAMPLING;
            break;
        }
        
        at_printf("Stopping SEN68 sampling...\r\n");
        result = sen68_stop_sampling();
        if (result == 0) {
            sen68_at_state = SEN68_AT_STATE_IDLE;
            at_printf("SEN68 sampling stopped successfully\r\n");
        } else {
            at_printf("Failed to stop sampling (error: %d)\r\n", result);
            error_no = SEN68_AT_ERR_SENSOR_ERROR;
        }
        break;
        
    default:
        RTK_LOGW(TAG, "Invalid operation: %d\r\n", operation);
        at_printf("Error: Invalid operation: %d\r\n", operation);
        error_no = SEN68_AT_ERR_INVALID_PARAM;
        break;
    }
    
end:
    if (error_no == SEN68_AT_ERR_OK) {
        at_printf(ATCMD_OK_END_STR);
    } else {
        at_printf(ATCMD_ERROR_END_STR, error_no);
        if (error_no == SEN68_AT_ERR_INVALID_PARAM) {
            sen68_at_help();
        }
    }
}

// At command table

log_item_t at_sen68_items[] = {
    {"+SEN68", at_sen68, {NULL, NULL}},
};

void print_sen68_at(void)
{
    int i, cmd_len;
    
    cmd_len = sizeof(at_sen68_items) / sizeof(at_sen68_items[0]);
    for (i = 0; i < cmd_len; i++) {
        at_printf("AT%s\r\n", at_sen68_items[i].log_cmd);
    }
}

void at_sen68_init(void)
{
    // Register the at command to the system

    atcmd_service_add_table(at_sen68_items, sizeof(at_sen68_items) / sizeof(at_sen68_items[0]));
    RTK_LOGI(TAG, "SEN68 AT commands initialized (improved version)\r\n");
}