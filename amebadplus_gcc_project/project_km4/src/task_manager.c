#include "task_manager.h"
#include "multi_button.h"
#include "Lcd.h"
#include "step_motor.h"
#include "gpio_api.h"  
#include <stdio.h>

/*========================================= GPIO configuration definition =====================================*/
// Key GPIO pin definition -Modify according to actual hardware connection

#define POWER_BUTTON_PIN        _PA_12    // Power button pins


#define POWER_BUTTON_ID         0           // Power button id


// Gpio object definition

static gpio_t power_button_gpio;

/*======================================= Global variable definition ===================================*/
rtos_task_t key_task_handle = NULL;
rtos_task_t motor_task_handle = NULL;

// Inter-task communication flags

volatile uint8_t lcd_update_flag = 0;
volatile uint8_t motor_control_flag = 0;
volatile uint8_t system_power_state = 1; // 1=Open, 0=Off


// Key object definition

static Button power_button;

/*=============================================================================*/
void power_button_callback(Button* handle)
{
     UNUSED(handle);
    printf("power button pressed\n");
    
}
// GPIO Read Function Example -Need to be modified according to actual hardware
// Note: What the key library requires is the uint8_t (*pin_level)(uint8_t button_id) format

uint8_t read_button_gpio_level(uint8_t button_id)
{
    // Read the corresponding gpio status according to the button id

    switch (button_id) {
        case POWER_BUTTON_ID: // Power button

            return gpio_read(&power_button_gpio);
            
            
        default:
            return 1; // Returns the default state not pressed (high level)

    }
}

/*====================================== GPIO initialization function ======================================*/
static void button_gpio_init(void)
{
    // Initialize the power button gpio

    gpio_init(&power_button_gpio, POWER_BUTTON_PIN);
    gpio_dir(&power_button_gpio, PIN_INPUT);    // Set to input mode

    gpio_mode(&power_button_gpio, PullUp);      // Pull-up resistor, pressing the button to low level

    
}

/*======================================= Task function implementation ======================================*/

/**
 * @brief key scanning task -5ms periodic scanning
 */
void key_scan_task(void *param)
{
    UNUSED(param);
    
    printf("Key scan task started\n");
    
    // Initialize the key gpio

    button_gpio_init();
    
    // Initialize the key object
    // button_init(Button*handle, uint8_t(*pin_level)(uint8_t), uint8_t active_level, uint8_t button_id)

    button_init(&power_button, read_button_gpio_level, 0, POWER_BUTTON_ID); // Active low level, key id=0

    
    // Register key callback

    button_attach(&power_button, BTN_SINGLE_CLICK, power_button_callback);

    // Start button detection

    button_start(&power_button);
    
    while (1) {
        // Call key scanning processing

        button_ticks();
       
        // 5ms cycle scan

        rtos_time_delay_ms(5);
    }
}

/**
 * @brief Motor control tasks
 */
void motor_control_task(void *param)
{
    UNUSED(param);
    
    printf("Motor control task started\n");
    
    while (1) {
        if (motor_control_flag && system_power_state) {
            switch (motor_control_flag) {
                case 1: // Turning forward

                    printf("Motor forward rotation\n");
                    stepper_motor_set_speed_profile(MOTOR_BASE, 900, 30);
                    // Here you can add specific motor control logic

                    break;
                    
                case 2: // Reversal

                    printf("Motor reverse rotation\n");
                    stepper_motor_set_speed_profile(MOTOR_BASE, -900, 30);
                    // Here you can add specific motor control logic

                    break;
                    
                default:
                    break;
            }
            
            motor_control_flag = 0; // Clear the sign

        }
        
        // 10ms cycle check

        rtos_time_delay_ms(10);
    }
}


/*=======================================================================================*/


void set_motor_control_flag(uint8_t direction)
{
    motor_control_flag = direction;
}

void set_system_power_state(uint8_t state)
{
    system_power_state = state;
    printf("System power state changed to: %s\n", state ? "ON" : "OFF");
}

/*======================================= Task Management Function ========================================*/

/**
 * @brief Initialize the task management system
 */
void task_manager_init(void)
{
    printf("Task manager initializing...\n");
    
    // Initialize related hardware modules
    // Initialize the stepper motor (if not initialized in app_example)

     stepper_motor_init();
    
    // Other hardware initializations can be added here

    
    printf("Task manager initialized successfully\n");
}

/**
 * @brief starts all tasks
 */
void task_manager_start_all(void)
{
    int ret;
    
    printf("Starting all application tasks...\n");
    
    // Create a key scan task -highest priority

    ret = rtos_task_create(&key_task_handle,
                          "KeyScanTask",
                          key_scan_task,
                          NULL,
                          KEY_TASK_STACK_SIZE,
                          KEY_TASK_PRIORITY);
    if (ret != RTK_SUCCESS) {
        printf("Failed to create key scan task! Error: %d\n", ret);
        return;
    }
    printf("Key scan task created successfully\n");
    
    // Create a motor control task -Medium priority

    ret = rtos_task_create(&motor_task_handle,
                          "MotorTask",
                          motor_control_task,
                          NULL,
                          MOTOR_TASK_STACK_SIZE,
                          MOTOR_TASK_PRIORITY);
    if (ret != RTK_SUCCESS) {
        printf("Failed to create motor control task! Error: %d\n", ret);
        return;
    }
    printf("Motor control task created successfully\n");
    
    printf("All tasks started successfully!\n");
}

/**
 * @brief stop all tasks
 */
void task_manager_stop_all(void)
{
    printf("Stopping all application tasks...\n");
    
    if (key_task_handle != NULL) {
        rtos_task_delete(key_task_handle);
        key_task_handle = NULL;
        printf("Key scan task stopped\n");
    }
    
    if (motor_task_handle != NULL) {
        rtos_task_delete(motor_task_handle);
        motor_task_handle = NULL;
        printf("Motor control task stopped\n");
    }
  
    printf("All tasks stopped\n");
}