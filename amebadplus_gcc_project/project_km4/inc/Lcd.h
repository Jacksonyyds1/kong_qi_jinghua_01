
#ifndef __LCD_RTL8721DCM_H__
#define __LCD_RTL8721DCM_H__

#include "ameba_soc.h"
#include "os_wrapper.h"

// Lcd size definition

 #define LCD_W               240
#define LCD_H                240

//ST7789V2 Offset

#define ST7789V2_X_OFFSET    0
#define ST7789V2_Y_OFFSET    0

// Brush color definition

#define WHITE               0xFFFF
#define BLACK               0x0000	  
#define BLUE                0x001F  
#define BRED                0XF81F
#define GRED                0XFFE0
#define GBLUE               0X07FF
#define RED                 0xF800  // Rgb:f f1100

#define ORANGE              0xFC00  // Rgb:f f8000

#define PINK                0XFAB9  // Rgb:f f57 ca

#define PURPLE              0X929F  // Rgb:9752 ff

#define MAGENTA             0xF81F
#define GREEN               0x0721  // Rgb:00 e50 b

#define CYAN                0x7FFF
#define YELLOW              0xFEE0  // Rgb:ffd d00

#define BROWN               0XBC40  // brown

#define BRRED               0XFC07  // Brown-red

#define GRAY                0X8430  // grey

#define DARKBLUE            0X01CF  // Dark blue

#define LIGHTBLUE           0X7D7C  // Light blue  

#define GRAYBLUE            0X5458  // Gray blue

#define LIGHTGREEN          0X841F  // Light green

#define LGRAY               0XC618  // Light gray (pannel), form background color

#define LGRAYBLUE           0XA651  // Light gray-blue (middle layer color)

#define LBBLUE              0X2B12  // Light brown blue (select the reverse color of the entry)


// Coordinate structure

typedef struct {
    uint16_t x_axis_value;
    uint16_t y_axis_value;
} STR_COORDINATE;

// Function declaration

void WriteData(uint8_t dat);
void WriteComm(uint8_t dat);
void LCD_WR_DATA(uint16_t dat);
void LCD_WR_REG(uint8_t dat);
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_Fill_FixedColor_Simple(uint8_t xsta, uint8_t xend, uint8_t ysta, uint8_t yend, uint16_t color);
void LCD_Display_FullScreen(uint16_t *flash_address);
void LCD_BacklightOnOff(uint8_t onoff);
void DisplayLCD_Init(void);

int LCD_Write_Buffer_DMA(const uint16_t *color_buffer, uint32_t pixel_count);
void LCD_Fill_Area_DMA(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void LCD_Display_Image_DMA(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *image_data);


#endif // Lcd rt l8721 dcm h