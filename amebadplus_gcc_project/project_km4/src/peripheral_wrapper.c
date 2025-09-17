#include "peripheral_wrapper.h"
#include "PeripheralNames.h" 

#include "serial_api.h"       // Uart related api

#include "spi_api.h"          // Spi related api


// Internal mapping function -map peripheral ID to specific Pin pins

static PinName get_uart_tx_pin(peripheral_id_t uart_id) {
    switch(uart_id) {
        case PERIPHERAL_UART_0: return _PA_7;  // UART0 TX pin

        case PERIPHERAL_UART_1: return _PA_14; // UART1 TX pin

        case PERIPHERAL_UART_2: return _PA_28; // UART2 TX pin

        default: return _PA_7;
    }
}

static PinName get_uart_rx_pin(peripheral_id_t uart_id) {
    switch(uart_id) {
        case PERIPHERAL_UART_0: return _PA_8;  // UART0 RX pin

        case PERIPHERAL_UART_1: return _PA_15; // UART1 RX pin

        case PERIPHERAL_UART_2: return _PA_29; // UART2 RX pin

        default: return _PA_8;
    }
}

static void get_spi_pins(peripheral_id_t spi_id, PinName *mosi, PinName *miso, PinName *sclk, PinName *cs) {
    switch(spi_id) {
        case PERIPHERAL_SPI_0:
            *mosi = _PA_23;  // SPI0 MOSI pin

            *miso = _PA_20;  // SPI0 MISO pin

            *sclk = _PA_30;  // SPI0 SCLK pin

            *cs   = _PA_21;  // SPI0 CS pin

            break;
        case PERIPHERAL_SPI_1:
            *mosi = _PA_12;  // SPI1 MOSI pin

            *miso = _PA_13;  // SPI1 MISO pin

            *sclk = _PA_11;  // SPI1 SCLK pin

            *cs   = _PA_10;  // SPI1 CS pin

            break;
        default:
            *mosi = _PA_23;
            *miso = _PA_20;
            *sclk = _PA_30;
            *cs   = _PA_21;
            break;
    }
}

// Implement interface functions

int peripheral_init_uart(peripheral_id_t uart_id) {
    PinName tx_pin = get_uart_tx_pin(uart_id);
    PinName rx_pin = get_uart_rx_pin(uart_id);
    
    // Using the actual mbed UART API -the parameters are TX and RX pins

    serial_t serial_obj;
    serial_init(&serial_obj, tx_pin, rx_pin);  // Correct parameters: TX pin, RX pin

    serial_baud(&serial_obj, 115200);          // Set baud rate

    serial_format(&serial_obj, 8, ParityNone, 1);  // 8 n1 format

    
    return 0;  // Return to 0 successfully

}

int peripheral_init_spi(peripheral_id_t spi_id) {
    PinName mosi, miso, sclk, cs;
    get_spi_pins(spi_id, &mosi, &miso, &sclk, &cs);
    
    // Using the actual mbed SPI API -Parameters are specific pins

    spi_t spi_obj;
    spi_init(&spi_obj, mosi, miso, sclk, cs);   // Correct parameters: MOSI, MISO, SCLK, CS pins

    spi_format(&spi_obj, 8, 0, 0);             // 8-bit data, mode 0

    spi_frequency(&spi_obj, 1000000);          // 1 m hz frequency

    
    return 0;  // Return to 0 successfully

}

#ifdef USE_CUSTOM_INIT_FUNCTIONS

int uart_init_with_name(UARTName uart_name) {
    serial_t serial_obj;
    serial_init(&serial_obj, uart_name, NC);
    serial_baud(&serial_obj, 115200);
    serial_format(&serial_obj, 8, ParityNone, 1);
    return 0;
}


int spi_init_with_name(SPIName spi_name) {
    spi_t spi_obj;
    spi_init(&spi_obj, NC, NC, NC, NC);
    spi_format(&spi_obj, 8, 0, 0);
    spi_frequency(&spi_obj, 1000000);
    return 0;
}
#endif