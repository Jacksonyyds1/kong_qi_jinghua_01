#ifndef __IO_DRIVER_H
#define __IO_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

// Real tek platform gpio header file

#include "ameba_soc.h"
#include "gpio_api.h"
#include "PinNames.h"

// Gpio object declaration

extern gpio_t wifi_rst_gpio;
extern gpio_t ionizer_gpio;
extern gpio_t uv_light_gpio;
extern gpio_t scd40_power_gpio;
extern gpio_t sen68_power_gpio;
extern gpio_t encoder_base_power_gpio;
extern gpio_t encoder_base_gpio;
extern gpio_t encoder_neck_power_gpio;
extern gpio_t encoder_neck_gpio;

#ifdef TEST_PIN 
extern gpio_t test_gpio;
#endif
// Test pin definition (optional)
 //#define TEST_PIN PA_10
// #define test_pin_on() gpio_write(&test_gpio, 1)
// #define test_pin_off() gpio_write(&test_gpio, 0)


// Wifi control pins

#define WIFI_RST_PIN    PA_1
#define WIFI_on()       gpio_write(&wifi_rst_gpio, 1)
#define WIFI_off()      gpio_write(&wifi_rst_gpio, 0)

/* // Ion generator control pins
#define IONIZER_PIN PB_10
#define ionizer_on() gpio_write(&ionizer_gpio, 1)
#define ionizer_off() gpio_write(&ionizer_gpio, 0)
#define ionizer_get_status() gpio_read(&ionizer_gpio)

// UV light control pins
#define UV_LIGHT_PIN PC_11
#define uv_light_on() gpio_write(&uv_light_gpio, 1)
#define uv_light_off() gpio_write(&uv_light_gpio, 0)
#define uv_light_get_status() gpio_read(&uv_light_gpio)

// SCD40 sensor power control pin
#define SCD40_POWER_PIN PC_14
#define scd40_power_on() gpio_write(&scd40_power_gpio, 1)
#define scd40_power_off() gpio_write(&scd40_power_gpio, 0) */

// Se n68 sensor power control pin

#define SEN68_POWER_PIN  PB_10
#define sen68_power_on()  gpio_write(&sen68_power_gpio, 1)
#define sen68_power_off() gpio_write(&sen68_power_gpio, 0)

// Base encoder related pins

#define ENCODER_BASE_POWER_PIN PB_7
#define ENCODER_BASE_PIN       PB_3
#define encoder_base_power_on()  gpio_write(&encoder_base_power_gpio, 1)
#define encoder_base_power_off() gpio_write(&encoder_base_power_gpio, 0)
#define encoder_base_read()      gpio_read(&encoder_base_gpio)

// Neck encoder related pins

#define ENCODER_NECK_POWER_PIN PA_12
#define ENCODER_NECK_PIN       PA_11
#define encoder_neck_power_on()  gpio_write(&encoder_neck_power_gpio, 1)
#define encoder_neck_power_off() gpio_write(&encoder_neck_power_gpio, 0)
#define encoder_neck_read()      gpio_read(&encoder_neck_gpio)



/**
 * @brief Initialize all IO pins
 */
void io_driver_init(void);

/**
 * @brief Deinitialize all IO pins
 */
void io_driver_deinit(void);

/**
 * @brief Get GPIO pin status
 * @param gpio_obj GPIO object pointer
 * @return Pin Status (0 or 1)
 */
int io_driver_get_pin_status(gpio_t *gpio_obj);

/**
 * @brief Set GPIO pin status
 * @param gpio_obj GPIO object pointer
 * @param value The value to set (0 or 1)
 */
void io_driver_set_pin_status(gpio_t *gpio_obj, int value);

#ifdef __cplusplus
}
#endif

#endif  // Io driver h