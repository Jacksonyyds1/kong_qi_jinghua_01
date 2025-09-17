#include "IO_driver.h"
#include <stdio.h>

// Gpio object definition

gpio_t wifi_rst_gpio;
gpio_t ionizer_gpio;
gpio_t uv_light_gpio;
gpio_t scd40_power_gpio;
gpio_t sen68_power_gpio;
gpio_t encoder_base_power_gpio;
gpio_t encoder_base_gpio;
gpio_t encoder_neck_power_gpio;
gpio_t encoder_neck_gpio;

#ifdef TEST_PIN
gpio_t test_gpio;
#endif

void io_driver_init(void)
{
    printf("IO Driver: Initializing GPIO pins...\n");

    // Initialize the WIFI reset pin (output)

    gpio_init(&wifi_rst_gpio, WIFI_RST_PIN);
    gpio_dir(&wifi_rst_gpio, PIN_OUTPUT);
    gpio_mode(&wifi_rst_gpio, PullNone);
    
   /*  // Initialize the ion generator control pin (output)
    gpio_init(&ionizer_gpio, IONIZER_PIN);
    gpio_dir(&ionizer_gpio, PIN_OUTPUT);
    gpio_mode(&ionizer_gpio, PullNone);
    
    // Initialize UV lamp control pin (output)
    gpio_init(&uv_light_gpio, UV_LIGHT_PIN);
    gpio_dir(&uv_light_gpio, PIN_OUTPUT);
    gpio_mode(&uv_light_gpio, PullNone);
    
    // Initialize the SCD40 power control pin (output)
    gpio_init(&scd40_power_gpio, SCD40_POWER_PIN);
    gpio_dir(&scd40_power_gpio, PIN_OUTPUT);
    gpio_mode(&scd40_power_gpio, PullNone); */
    
    // Initialize SEN68 power control pin (output)

    gpio_init(&sen68_power_gpio, SEN68_POWER_PIN);
    gpio_dir(&sen68_power_gpio, PIN_OUTPUT);
    gpio_mode(&sen68_power_gpio, PullNone);
    
    // Initialize the base encoder power control pin (output)

    gpio_init(&encoder_base_power_gpio, ENCODER_BASE_POWER_PIN);
    gpio_dir(&encoder_base_power_gpio, PIN_OUTPUT);
    gpio_mode(&encoder_base_power_gpio, PullNone);
    
    // Initialize the base encoder signal pin (input)

    gpio_init(&encoder_base_gpio, ENCODER_BASE_PIN);
    gpio_dir(&encoder_base_gpio, PIN_INPUT);
    gpio_mode(&encoder_base_gpio, PullUp);  // Use pull-up

    
    // Initialize the neck encoder power control pin (output)

    gpio_init(&encoder_neck_power_gpio, ENCODER_NECK_POWER_PIN);
    gpio_dir(&encoder_neck_power_gpio, PIN_OUTPUT);
    gpio_mode(&encoder_neck_power_gpio, PullNone);
    
    // Initialize the neck encoder signal pin (input)

    gpio_init(&encoder_neck_gpio, ENCODER_NECK_PIN);
    gpio_dir(&encoder_neck_gpio, PIN_INPUT);
    gpio_mode(&encoder_neck_gpio, PullUp);  // Use pull-up


#ifdef TEST_PIN
    // Initialize the test pin (output)

    gpio_init(&test_gpio, TEST_PIN);
    gpio_dir(&test_gpio, PIN_OUTPUT);
    gpio_mode(&test_gpio, PullNone);
#endif

    // Set the initial state of all output pins

    WIFI_off();                    // Ensure the initial shutdown of WIFI
   /*  ionizer_off(); //Ensure that the ion generator is initially shut down
    uv_light_off(); //Make sure the UV light is initially turned off
    scd40_power_off(); //Ensure that SCD40 power is initially turned off */
    sen68_power_off();            // Make sure the se n68 power supply is initially turned off

    encoder_base_power_off();     // Make sure the base encoder power is initially turned off

    encoder_neck_power_off();     // Ensure the neck encoder power is initially turned off


#ifdef TEST_PIN
    test_pin_off();               // Make sure the test pin is initially closed

#endif

    printf("IO Driver: GPIO initialization completed\n");
}

void io_driver_deinit(void)
{
    printf("IO Driver: Deinitializing GPIO pins...\n");
    
    // Turn off all output devices

    WIFI_off();
   /*  ionizer_off();
    uv_light_off();
    scd40_power_off(); */
    sen68_power_off();
    encoder_base_power_off();
    encoder_neck_power_off();

#ifdef TEST_PIN
    test_pin_off();
#endif

    // RealTek GPIO API usually does not require explicit deinitialization
    // If necessary, you can add the corresponding deinitialization code here

    
    printf("IO Driver: GPIO deinitialization completed\n");
}

int io_driver_get_pin_status(gpio_t *gpio_obj)
{
    if (gpio_obj == NULL) {
        printf("IO Driver: Error - NULL GPIO object\n");
        return -1;
    }
    
    return gpio_read(gpio_obj);
}

void io_driver_set_pin_status(gpio_t *gpio_obj, int value)
{
    if (gpio_obj == NULL) {
        printf("IO Driver: Error - NULL GPIO object\n");
        return;
    }
    
    gpio_write(gpio_obj, value ? 1 : 0);
}

// Debug and state functions

void io_driver_print_status(void)
{
    printf("=== IO Driver Status ===\n");
    printf("WIFI RST:            %d\n", gpio_read(&wifi_rst_gpio));
    printf("Ionizer:             %d\n", gpio_read(&ionizer_gpio));
    printf("UV Light:            %d\n", gpio_read(&uv_light_gpio));
    printf("SCD40 Power:         %d\n", gpio_read(&scd40_power_gpio));
    printf("SEN68 Power:         %d\n", gpio_read(&sen68_power_gpio));
    printf("Encoder Base Power:  %d\n", gpio_read(&encoder_base_power_gpio));
    printf("Encoder Base Signal: %d\n", gpio_read(&encoder_base_gpio));
    printf("Encoder Neck Power:  %d\n", gpio_read(&encoder_neck_power_gpio));
    printf("Encoder Neck Signal: %d\n", gpio_read(&encoder_neck_gpio));
    
#ifdef TEST_PIN
    printf("Test Pin:            %d\n", gpio_read(&test_gpio));
#endif
    printf("========================\n");
}