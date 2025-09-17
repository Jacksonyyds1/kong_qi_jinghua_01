#ifndef __SEN68_RTL8721DCM_H
#define __SEN68_RTL8721DCM_H

// Rt l8721 dcm platform header file

#include "ameba_soc.h"
#include "os_wrapper.h"
#include "i2c_api.h"
#include "gpio_api.h"
#include "IO_driver.h"  

// Keep the original SE n68 protocol definition

#include "sen68.h"

#ifdef __cplusplus
extern "C" {
#endif

#define I2C_SDA_PIN _PB_1
#define I2C_SCL_PIN _PB_0

// Platform adaptation function

uint8_t sen68_i2c_init(void);
uint8_t sen68_i2c_send_data(uint8_t addr, uint8_t *data, uint16_t len);
uint8_t sen68_i2c_receive_data(uint8_t addr, uint8_t *data, uint16_t len);
uint32_t sen68_get_tick(void);

#ifdef __cplusplus
}
#endif

#endif