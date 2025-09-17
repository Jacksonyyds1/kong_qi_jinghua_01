/*
 *LCD控制AT命令头文件 -与Lcd.c和lvg_lcd_adapter.c集成版本
 *文件: atcmd_lcd.h
 */

#ifndef __ATCMD_LCD_H__
#define __ATCMD_LCD_H__

#include "ameba_soc.h"
#include "Lcd.h"  // Introduce existing LCD control header files


// LCD AT command operation type

typedef enum {
    LCD_AT_OP_GET_STATUS = 0,     // Get status

    LCD_AT_OP_BACKLIGHT = 1,      // Backlight control

    LCD_AT_OP_FILL_SCREEN = 2,    // Fill the screen

    LCD_AT_OP_FILL_RECT = 3,      // Fill rectangle

    LCD_AT_OP_FILL_DMA = 4,       // Dma Fill

    LCD_AT_OP_LVGL_ENABLE = 5,    // Lvgl enable/disable

    LCD_AT_OP_LVGL_DEMO = 6,      // Lvgl Demo

    LCD_AT_OP_RESET = 7           // Reset lcd

} lcd_at_operation_t;

// Lvgl Demo Type

typedef enum {
    LCD_DEMO_LABEL = 0,           // Tag Demo

    LCD_DEMO_ANIMATION = 1        // Animation Demo

} lcd_demo_type_t;

// LCD AT命令控制结构体

typedef struct {
    bool display_on;              // Show switch status

    bool backlight_on;            // Backlight switch status

    uint8_t brightness;           // Brightness Percentage (0-100)

    bool lvgl_enabled;            // Lvgl enabled status

    uint16_t last_color;          // The last color used

    uint32_t fill_count;          // Fill operation count

} lcd_at_control_t;

// Common color definitions (from Lcd.h, relisted here for easy reference)
// RGB565 format color value

#define LCD_COLOR_WHITE     0xFFFF    // White

#define LCD_COLOR_BLACK     0x0000    // black

#define LCD_COLOR_RED       0xF800    // red

#define LCD_COLOR_GREEN     0x0721    // Green (corrected value)

#define LCD_COLOR_BLUE      0x001F    // blue

#define LCD_COLOR_YELLOW    0xFEE0    // yellow

#define LCD_COLOR_CYAN      0x7FFF    // blue

#define LCD_COLOR_MAGENTA   0xF81F    // Magenta

#define LCD_COLOR_ORANGE    0xFC00    // orange color

#define LCD_COLOR_PURPLE    0x929F    // Purple

#define LCD_COLOR_PINK      0xFAB9    // pink

#define LCD_COLOR_BROWN     0xBC40    // brown

#define LCD_COLOR_GRAY      0x8430    // grey


// Screen size limit (from lcd.h)

#define LCD_AT_MAX_WIDTH    240       // Maximum width

#define LCD_AT_MAX_HEIGHT   240       // Maximum height


// Brightness control range

#define LCD_AT_MIN_BRIGHTNESS   0     // Minimum brightness

#define LCD_AT_MAX_BRIGHTNESS   100   // Maximum brightness


// Function declaration

void at_lcd_init(void);
void print_lcd_at(void);
void at_lcd(void *arg);
void at_screen(void *arg);

#endif /* Atcmd lcd h */