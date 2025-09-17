#ifndef __TASK_MANAGER_H__
#define __TASK_MANAGER_H__

#include "ameba_soc.h"
#include "os_wrapper.h"

/*=================================================================================*/
#define KEY_TASK_PRIORITY        2    // The highest priority of key tasks

#define MOTOR_TASK_PRIORITY      3    // Medium priority for motor control tasks  



/*======================================= Task stack size =======================================*/
#define KEY_TASK_STACK_SIZE      1024   // Key task stack

#define MOTOR_TASK_STACK_SIZE    2048   // Motor task stack



/*======================================= Task status control ====================================*/
typedef enum {
    TASK_STATE_STOP = 0,
    TASK_STATE_RUNNING,
    TASK_STATE_SUSPEND
} task_state_t;

/*===================================== Global variable declaration ====================================*/
extern rtos_task_t key_task_handle;
extern rtos_task_t motor_task_handle;


extern volatile uint8_t motor_control_flag;
extern volatile uint8_t system_power_state;

/*=========================================== Function Declaration ==================================*/
// Task management functions

void task_manager_init(void);
void task_manager_start_all(void);
void task_manager_stop_all(void);

// Each task function

void key_scan_task(void *param);
void motor_control_task(void *param);


// Inter-task communication functions

void set_motor_control_flag(uint8_t direction);
void set_system_power_state(uint8_t state);

#endif // Task manager h