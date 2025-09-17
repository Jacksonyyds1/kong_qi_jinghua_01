// RTL8721DCM LCD migration code -lcd.c

#include "ameba_soc.h"
#include "os_wrapper.h"
#include "spi_api.h"
#include "spi_ex_api.h"
#include "gpio_api.h"
#include "ameba_gdma.h"
#include "Lcd.h"
#include "images.h"  


#ifndef DelayMs
#define DelayMs(ms) rtos_time_delay_ms(ms)
#endif


//static void LCD_Display_FullScreen_2(const uint16_t *flash_address);
// SPI Objects

static spi_t spi_master;


#define DMA_BLOCK_SIZE  4096 // Dma transport block size



//static void LCD_Display_FullScreen_2(uint16_t *flash_address);


// LCD control pin macro definition -need to be modified according to actual hardware connection

#define LCD_RES_PIN         _PB_22
#define LCD_DC_PIN          _PA_31


// SPI pin definition -need to be modified according to actual hardware connection

#define SPI_MOSI_PIN        _PA_27
#define SPI_MISO_PIN        _PA_30
#define SPI_SCLK_PIN        _PA_26
#define SPI_CS_PIN          _PB_17
#define LCD_BL_PIN          _PA_23



// Gpio control macros

#define LCD_RES_Set()       gpio_write(&lcd_res_gpio, 1)
#define LCD_RES_Clr()       gpio_write(&lcd_res_gpio, 0)
#define LCD_DC_Set()        gpio_write(&lcd_dc_gpio, 1)
#define LCD_DC_Clr()        gpio_write(&lcd_dc_gpio, 0)
#define LCD_CS_Set()        gpio_write(&lcd_cs_gpio, 1)
#define LCD_CS_Clr()        gpio_write(&lcd_cs_gpio, 0)
#define LCD_BL_Set()        gpio_write(&lcd_bl_gpio, 1)
#define LCD_BL_Clr()        gpio_write(&lcd_bl_gpio, 0)

// Gpio Objects

static gpio_t lcd_res_gpio;
static gpio_t lcd_dc_gpio;
static gpio_t lcd_cs_gpio;
static gpio_t lcd_bl_gpio;

// Transmission status tracking

typedef struct {
    volatile bool transfer_active;
    uint32_t transfer_count;
    uint32_t error_count;
} lcd_transfer_status_t;

static lcd_transfer_status_t transfer_status = {0};

// Spi transfer complete callback

static void lcd_spi_dma_callback(uint32_t id, SpiIrq event)
{
    UNUSED(id);
    
    if (event == SpiTxIrq) {
        transfer_status.transfer_active = false;
        transfer_status.transfer_count++;
        // Processing after transmission is completed (if required)

    } else {
        transfer_status.error_count++;
        printf("[ERROR] SPI DMA transfer error\n");
    }
}

// Gpio Initialization

static void LCD_GPIO_Init(void)
{
    // Initialize the reset pin

    gpio_init(&lcd_res_gpio, LCD_RES_PIN);
    gpio_dir(&lcd_res_gpio, PIN_OUTPUT);
    gpio_mode(&lcd_res_gpio, PullUp);
    
    // Initialize data/command selection pins

    gpio_init(&lcd_dc_gpio, LCD_DC_PIN);
    gpio_dir(&lcd_dc_gpio, PIN_OUTPUT);
    gpio_mode(&lcd_dc_gpio, PullUp);
    
    // Initialize chip selection pins

    gpio_init(&lcd_cs_gpio, SPI_CS_PIN);
    gpio_dir(&lcd_cs_gpio, PIN_OUTPUT);
    gpio_mode(&lcd_cs_gpio, PullUp);
    
    // Initialize the backlit pin
   gpio_init(&lcd_bl_gpio, LCD_BL_PIN);
   gpio_dir(&lcd_bl_gpio, PIN_OUTPUT);
   gpio_mode(&lcd_bl_gpio, PullUp); 
   /*  fan_pwm.pwm_idx = 2;  // Using Channel 2

    fan_pwm.period = 0;
    pwmout_init(&fan_pwm, FAN_PWM_PIN);
    pwmout_period_us(&fan_pwm, 1000000 / FAN_PWM_FREQ); // Set the pwm cycle

    pwmout_write(&fan_pwm, 1.0); // The initial duty cycle is 0 */

    // Initialization status

    LCD_CS_Set();
    LCD_DC_Set();
    LCD_RES_Set();
    LCD_BL_Set();
}

// Spi Initialization

static void LCD_SPI_Init(void)
{
    // Initialize spi

    spi_init(&spi_master, SPI_MOSI_PIN, SPI_MISO_PIN, SPI_SCLK_PIN, SPI_CS_PIN);
    spi_format(&spi_master, 8, 0, 0);  // 8-bit data, mode 0

    spi_frequency(&spi_master, 20000000);  // 20 m hz

    printf("SPI initialized with MOSI: %d, MISO: %d, SCLK: %d, CS: %d\n",
           SPI_MOSI_PIN, SPI_MISO_PIN, SPI_SCLK_PIN, SPI_CS_PIN);
}
/*******************************************SPI_DMA start*************************************************************************/
// Dma initialization

static void LCD_DMA_Init(void)
{
     spi_irq_hook(&spi_master, lcd_spi_dma_callback, 0);
}

static int LCD_SPI_DMA_Write(uint8_t *data, uint32_t length)
{
    if (data == NULL || length == 0) {
        return -1;
    }
    if(spi_master.state & SPI_STATE_TX_BUSY){

        printf("[WARN] SPI busy, wating ...\n");
        return -2;
    }
    // Manual control of cs (maintain LCD timing control)

    LCD_CS_Clr();  
    int result = spi_master_write_stream_dma(&spi_master, (char*)data, length);

    if(result != HAL_OK){
        LCD_CS_Set(); 
        transfer_status.error_count++;
        printf("[ERROR] SPI DMA write failed, result: %d\n", result);
        return -3;
    }
    transfer_status.transfer_active = true;
    uint32_t timeout = 1000+ (length / 10000);

    while(transfer_status.transfer_active && (spi_master.state & SPI_STATE_TX_BUSY)&& timeout--){
        rtos_time_delay_ms(1);  // Wait for the transfer to complete

    }
    LCD_CS_Set();  // Set the CS high level after the transmission is completed


    if (timeout == 0){
        printf("[ERROR] Transfer timeout\n");
        return -4;
    }
    return 0;
}

// Batch writing of 16-bit image data

int LCD_Write_Buffer_DMA(const uint16_t *color_buffer, uint32_t pixel_count)
{
    if (color_buffer == NULL || pixel_count == 0) {
        return -1;
    }
    
    uint32_t chunk_pixels = DMA_BLOCK_SIZE / 2; 

    //Allocate a fixed size byte buffer

    uint8_t *byte_buffer = (uint8_t *)rtos_mem_malloc(DMA_BLOCK_SIZE);
    if (byte_buffer == NULL) {
        printf("Memory allocation failed for DMA buffer\n");
        return -1;
    }

    uint32_t remaining_pixels = pixel_count;
    uint32_t processed = 0;
    int result = 0;

    while (remaining_pixels > 0) {
        uint32_t current_pixels = (remaining_pixels > chunk_pixels) ? chunk_pixels : remaining_pixels;
        
        // Convert the data of the current block into an 8-bit byte sequence

        for (uint32_t i = 0; i < current_pixels; i++) {
            uint16_t pixel = color_buffer[processed + i];
            byte_buffer[i * 2] = (pixel >> 8) & 0xFF;      // High bytes

            byte_buffer[i * 2 + 1] = pixel & 0xFF;         // Low bytes

        }
        
        // Perform dma transfer

        result = LCD_SPI_DMA_Write(byte_buffer, current_pixels * 2);

        if(result !=0){
            printf("[ERROR] Chunk %lu transfer failed\n", processed / current_pixels);
        }
        remaining_pixels -= current_pixels;
        processed += current_pixels;
        
    }
    
    rtos_mem_free(byte_buffer);

    return result;
}
// Use dma area to fill color

void LCD_Fill_Area_DMA(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    // Parameter verification

    if (x1 >= LCD_W || y1 >= LCD_H || x2 >= LCD_W || y2 >= LCD_H || x1 > x2 || y1 > y2) {
        printf("[ERROR] Invalid fill area parameters\n");
        return;
    }
    
    uint32_t total_pixels = (x2 - x1 + 1) * (y2 - y1 + 1);
    
    // Set the display area

    LCD_Address_Set(x1, y1, x2, y2);
    
    const uint32_t FILL_CHUNK = DMA_BLOCK_SIZE;
    uint8_t *fill_buffer = (uint8_t *)rtos_mem_malloc(FILL_CHUNK);
    
    if (fill_buffer == NULL) {
        printf("[ERROR] Fill buffer allocation failed\n");
        return;
    }
    
    // Prefill color data

    uint32_t fill_pixels = FILL_CHUNK / 2;
    for (uint32_t i = 0; i < fill_pixels; i++) {
        fill_buffer[i * 2] = (color >> 8) & 0xFF;
        fill_buffer[i * 2 + 1] = color & 0xFF;
    }
    
    // Block filling

    uint32_t remaining_pixels = total_pixels;
    uint32_t blocks = 0;
    
    while (remaining_pixels > 0) {
        uint32_t current_pixels = (remaining_pixels > fill_pixels) ? fill_pixels : remaining_pixels;
        
        
        if (LCD_SPI_DMA_Write(fill_buffer, current_pixels * 2) != 0) {
            printf("[ERROR] Fill block %lu failed\n", blocks);
            break;
        }
        
        remaining_pixels -= current_pixels;
        blocks++;
    }
    
    rtos_mem_free(fill_buffer);
    printf("[INFO] Fill completed: %lu blocks\n", blocks);
}

// Display image buffer (using dma)

void LCD_Display_Image_DMA(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *image_data)
{
    if (image_data == NULL || x + width > LCD_W || y + height > LCD_H) {
        return;
    }
    
    // Set the display area

    LCD_Address_Set(x, y, x + width - 1, y + height - 1);
    
    // Use new official api to transfer

    uint32_t total_pixels = width * height;
    if (LCD_Write_Buffer_DMA(image_data, total_pixels) != 0) {
        printf("[ERROR] Image display failed\n");
    } else {
        printf("[INFO] Image displayed: %dx%d at (%d,%d)\n", width, height, x, y);
    }
}

/*******************************************SPI_DMA end*************************************************************/
// Write a single data

void WriteData(uint8_t dat)
{
    LCD_CS_Clr();
    spi_master_write(&spi_master, dat);
    LCD_CS_Set();
}

// Write command

void WriteComm(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Clr();  // Write a command

    spi_master_write(&spi_master, dat);
    LCD_CS_Set();
    LCD_DC_Set();  // Write data

}

// Lcd writes 16-bit data

void LCD_WR_DATA(uint16_t dat)
{
    LCD_CS_Clr();
    spi_master_write(&spi_master, dat >> 8);
    spi_master_write(&spi_master, dat & 0xFF);
    LCD_CS_Set();
}

// Lcd write register

void LCD_WR_REG(uint8_t dat)
{
    LCD_CS_Clr();
    LCD_DC_Clr();  // Write a command

    spi_master_write(&spi_master, dat);
    LCD_CS_Set();
    LCD_DC_Set();  // Write data

}

// Set the display address

void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WR_REG(0x2a);  // Column address settings

    LCD_WR_DATA(x1+ST7789V2_X_OFFSET);// 
    LCD_WR_DATA(x2+ST7789V2_X_OFFSET);// 
    LCD_WR_REG(0x2b);  // Line address settings

    LCD_WR_DATA(y1+ST7789V2_Y_OFFSET);
    LCD_WR_DATA(y2+ST7789V2_Y_OFFSET);
    LCD_WR_REG(0x2c);  // Memory writing

}

// Simplified fill function (not using dma)

void LCD_Fill_FixedColor_Simple(uint8_t xsta, uint8_t xend, uint8_t ysta, uint8_t yend, uint16_t color)
{
    uint32_t total_pixels;
    uint32_t i;
    
    if (xsta >= LCD_W || ysta >= LCD_H || xend > LCD_W || yend > LCD_H || xsta >= xend || ysta >= yend)
        return;
    
    LCD_Address_Set(xsta, ysta, xend, yend);
    
    total_pixels = (xend - xsta + 1) * (yend - ysta + 1);
    
    LCD_CS_Clr();
    for (i = 0; i < total_pixels; i++) {
        spi_master_write(&spi_master, color >> 8);
        spi_master_write(&spi_master, color & 0xFF);
    }
    LCD_CS_Set();
}

// Lcd initialization

void DisplayLCD_Init(void)
{
    // Initialize gpio

    LCD_GPIO_Init();
    
    spi_master.spi_idx = MBED_SPI1;

    // Initialize spi

    LCD_SPI_Init();
    
    // Initialize dma

    LCD_DMA_Init();
    
    // Backlight on
    //LCD_BL_Set();

    
    // Reset timing

    LCD_RES_Set();
    DelayMs(100);
    LCD_RES_Clr();
    DelayMs(100);
    LCD_RES_Set();
    DelayMs(120);
    
       // Complete s t7789 v2 initialization sequence

    WriteComm(0x11);     // Sleep out

    DelayMs(120);
    
    WriteComm(0x36);     // Memory Access Control

    WriteData(0x00);     // or 0xC8 if BGR format is required

    
    WriteComm(0x3A);     // Pixel Format Set

    WriteData(0x05);     // 16-bit RGB565

    
    WriteComm(0xB2);     // Porch Setting

    WriteData(0x0C);
    WriteData(0x0C);
    WriteData(0x00);
    WriteData(0x33);
    WriteData(0x33);
    
    WriteComm(0xB7);     // Gate Control

    WriteData(0x71);
    
    WriteComm(0xBB);     // VCOM Setting

    WriteData(0x3B);
    
    WriteComm(0xC0);     // LCM Control

    WriteData(0x2C);
    
    WriteComm(0xC2);     // VDV and VRH Command Enable

    WriteData(0x01);
    
    WriteComm(0xC3);     // VRH Set

    WriteData(0x13);
    
    WriteComm(0xC4);     // VDV Set

    WriteData(0x20);
    
    WriteComm(0xC6);     // Frame Rate Control

    WriteData(0x0F);
    
    WriteComm(0xD0);     // Power Control 1

    WriteData(0xA4);
    WriteData(0xA1);
    
    WriteComm(0xD6);     
    WriteData(0xA1);
    
    // Gamma correction

    WriteComm(0xE0);
    WriteData(0xD0); 
    WriteData(0x08);
    WriteData(0x0A); 
    WriteData(0x0D);
    WriteData(0x0B);
    WriteData(0x07); 
    WriteData(0x21); 
    WriteData(0x33);
    WriteData(0x39);
    WriteData(0x39); 
    WriteData(0x16);
    WriteData(0x16);
    WriteData(0x1F);
    WriteData(0x3C);
    
    // Negative gamma correction

    WriteComm(0xE1);
    WriteData(0xD0); 
    WriteData(0x00); 
    WriteData(0x03);
    WriteData(0x01);
    WriteData(0x00); 
    WriteData(0x10); 
    WriteData(0x21); 
    WriteData(0x32);
    WriteData(0x38);
    WriteData(0x16); 
    WriteData(0x14);
    WriteData(0x14);
    WriteData(0x20);
    WriteData(0x3D);
    
    WriteComm(0x21);     // Display Inversion On

    DelayMs(120);
    
    WriteComm(0x29);     // Display On

    DelayMs(120);
    
    // Fill in black

    LCD_Fill_FixedColor_Simple(0, LCD_W-1, 0,LCD_H-1, BLACK);
    LCD_Display_Image_DMA(0,0,240,240, loading_frame);
    printf("LCD initialized successfully\n");
   // DelayMs(1000);
    // LCD_Fill_FixedColor_Simple(0, LCD_W-1, 0,LCD_H-1, WHITE);
    // DelayMs(1000);
     //LCD_Display_FullScreen_2(epd_bitmap_);
     //LCD_Display_Image_DMA(0,0, 240, 57, epd_bitmap_);


}

// Show full screen picture

void LCD_Display_FullScreen(uint16_t *flash_address)
{
    uint32_t total_pixels = LCD_W * LCD_H;
    uint32_t i;
    
    LCD_Address_Set(0, 0, LCD_W-1, LCD_H-1);
    
    LCD_CS_Clr();
    for (i = 0; i < total_pixels; i++) {
        spi_master_write(&spi_master, flash_address[i] >> 8);
        spi_master_write(&spi_master, flash_address[i] & 0xFF);
    }
    LCD_CS_Set();
}


// Backlight control

void LCD_BacklightOnOff(uint8_t onoff)
{
    if (onoff) {
        LCD_BL_Set();
    } else {
        LCD_BL_Clr();
    }
}