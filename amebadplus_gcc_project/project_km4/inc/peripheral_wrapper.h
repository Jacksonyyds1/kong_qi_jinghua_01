#ifndef PERIPHERAL_WRAPPER_H
#define PERIPHERAL_WRAPPER_H

#ifdef __cplusplus
extern "C" {
#endif

// Define your own peripheral id enumeration (pure integer)

typedef enum {
    PERIPHERAL_UART_0 = 0,
    PERIPHERAL_UART_1 = 1,
    PERIPHERAL_UART_2 = 2,
    PERIPHERAL_SPI_0 = 0,
    PERIPHERAL_SPI_1 = 1,
    PERIPHERAL_I2C_0 = 0,
    PERIPHERAL_I2C_1 = 1,
} peripheral_id_t;

// Provide c interface function

int peripheral_init_uart(peripheral_id_t uart_id);
int peripheral_init_spi(peripheral_id_t spi_id);
int peripheral_init_i2c(peripheral_id_t i2c_id);

// If you need to declare these functions, you can add the following statement

#ifdef USE_CUSTOM_INIT_FUNCTIONS
// Declare a custom initialization function

int uart_init_with_name(UARTName uart_name);
int spi_init_with_name(SPIName spi_name);
#endif

#ifdef __cplusplus
}
#endif

#endif