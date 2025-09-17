#ifndef LVG_LCD_ADAPTER_H
#define LVG_LCD_ADAPTER_H


// Lvgl Initialization

int lvgl_init_with_your_lcd(void);

// Lvgl deinitialization

void lvgl_deinit(void);

// Create a demo tag

void lvgl_demo_label(void);

void create_animation_demo(void);

void lvgl_stop_task(void);

#endif // Lvgl lcd adapter h