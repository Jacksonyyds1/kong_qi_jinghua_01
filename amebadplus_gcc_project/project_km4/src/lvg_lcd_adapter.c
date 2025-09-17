/*
 *LVGL 8.3 Compatible LCD Adapter for Realtek AmebaDPlus
 *Modified to be compatible with LVGL 8.3 API and connect to LCD DMA functions
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "lvgl.h"
#include "os_wrapper.h"
#include "Lcd.h"  // Add lcd header file

#include "lvg_lcd_adapter.h"

// LCD configuration parameters -Modify according to actual LCD

#define LCD_W               240
#define LCD_H               240
#define LVGL_TICK_PERIOD    5    // 5ms


// Display buffer -resize according to actual memory conditions

#define BUFFER_LINES 240
static uint8_t g_draw_buf_1[LCD_W * BUFFER_LINES * 2];  // 2 bytes per pixel for RGB565

static uint8_t g_draw_buf_2[LCD_W * BUFFER_LINES * 2];  // The second buffer, optional


// Driver structure used in LVGL 8.3

static lv_disp_drv_t g_disp_drv;       // Display driver configuration

static lv_disp_draw_buf_t g_disp_buf;  // Draw buffer management

static lv_disp_t *g_display = NULL;    // Display device handle


// Add global control variables

static volatile bool lvgl_task_running = false;
static rtos_task_t lvgl_task_handle = NULL;

// Function declaration

static void lvgl_flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);
uint32_t lvgl_tick_get_cb(void);

/**
 *LVGL tick callback function
 *Used to obtain system time, LVGL 8.3 supports custom tick sources
 */
uint32_t lvgl_tick_get_cb(void)
{
    return rtos_time_get_current_system_time_ms();
}

/**
 *Display refresh callback function -LVGL's core interface
 * 
 *Working principle:
 *1. LVGL draws UI elements in memory
 *2. Call this function when the screen needs to be updated
 *3. This function is responsible for transferring image data in memory to LCD hardware
 *Parameter explanation:
 *-disp_drv: Display driver object
 *-area: The screen area that needs to be refreshed (rectangle)
 *-color_p: Pointer to image data (RGB565 format)
 */
static void lvgl_flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    // Check the validity of parameters

    if (area == NULL || color_p == NULL) {
        lv_disp_flush_ready(disp_drv);
        return;
    }
    
    // Calculate the display area parameters

    uint16_t x1 = area->x1;
    uint16_t y1 = area->y1;
    uint16_t x2 = area->x2;
    uint16_t y2 = area->y2;
    uint16_t width = x2 - x1 + 1;
    uint16_t height = y2 - y1 + 1;
    
    // Set the LCD display window

    LCD_Address_Set(x1, y1, x2, y2);
    
    //Calculate the number of pixels

    uint32_t pixel_count = width * height;
    
    // Calling lcd's DMA transmission function

    LCD_Write_Buffer_DMA((const uint16_t*)color_p, pixel_count);
  

    // Notify lvgl to be refreshed

    lv_disp_flush_ready(disp_drv);
}

/**
 *LVGL task processing function
 */
void lvgl_task_handler(void *param)
{
    (void)param;  // Avoid unused parameter warnings

    
    while (lvgl_task_running) {
        // Handle lvgl events and draw

        uint32_t time = lv_timer_handler();
        
        // Delay, adjust according to actual needs

        rtos_time_delay_ms(time);
    }
    printf("LVGL task stopped\n");
    lvgl_task_handle = NULL;
    rtos_task_delete(NULL); 
}
// Add task stop function

void lvgl_stop_task(void)
{
    if (lvgl_task_running) {
        lvgl_task_running = false;
        
        // Wait for the end of the mission

        while (lvgl_task_handle != NULL) {
            rtos_time_delay_ms(10);
        }
        
        printf("LVGL task stopped successfully\n");
    }
}
/**
 *Initialize LVGL and LCD adapters
 *Compatible with LVGL 8.3 API and initialize LCD hardware
 */
int lvgl_init_with_your_lcd(void)
{
    // Set task run flags

    lvgl_task_running = true;
    // 1. Initialize LVGL

    printf("Initializing LVGL...\n");
    lv_init();
    
    // 2. Initialize the drawing buffer (LVGL 8.3 method)

    lv_disp_draw_buf_init(&g_disp_buf, g_draw_buf_1,g_draw_buf_2 , LCD_W * LCD_H);

    // 3. Initialize the display driver (LVGL 8.3 mode)

    lv_disp_drv_init(&g_disp_drv);
    g_disp_drv.hor_res = LCD_W;
    g_disp_drv.ver_res = LCD_H;
    g_disp_drv.flush_cb = lvgl_flush_cb;  // Use the modified callback function

    g_disp_drv.draw_buf = &g_disp_buf;
    
    // Optional: Set full refresh mode

    g_disp_drv.full_refresh = 0;  // 0 is partial refresh, 1 is full refresh

    
    // 4. Register the display driver

    g_display = lv_disp_drv_register(&g_disp_drv);
    if (g_display == NULL) {
        printf("Failed to register LVGL display driver\n");
        return -1;
    }
    // 5. Create LVGL tasks
    // Adjust stack size and priority according to actual needs

    if (rtos_task_create(NULL, 
                        "lvgl_task", 
                        lvgl_task_handler, 
                        NULL, 
                        2048, 
                        4) != 0) {  // Use specific values instead of tsk idle priority

        printf("Failed to create LVGL task\n");
        lvgl_task_running = false;
        return -4;
    }
    
    printf("LVGL 8.3 initialization completed successfully\n");
    return 0;
}

/**
 *Get the display object pointer
 */
lv_disp_t* lvgl_get_display(void)
{
    return g_display;
}

/**
 *Example: Create a simple tag test
 */
void lvgl_demo_label(void)
{
    // 1. Set the screen background color (through the LVGL system)

    lv_obj_t *screen = lv_scr_act();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), LV_PART_MAIN);  // Black background

    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);  // Totally opaque

    
    // 2. Create a tag

    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, "Hello LVGL 8.3!\nLCD DMA Connected!");
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
    
    // 3. Set the label text color to white (displayed on a black background)

    lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
        
    printf("LVGL demo created with black background\n");
}
// Animation callback wrapping function

static void anim_x_cb(void *obj, int32_t value)
{
    lv_obj_set_x((lv_obj_t*)obj, (lv_coord_t)value);
}
// =========================================================================================
// 3. Animation effect
// =========================================================================================

void create_animation_demo(void)
{
     // First set the screen background to black

    lv_obj_t *screen = lv_scr_act();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    
    // Create blocks (slightly optimized)

    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_set_size(box, 40, 40);  // A little smaller

    lv_obj_set_style_bg_color(box, lv_color_hex(0xFFFF00), LV_PART_MAIN);
    lv_obj_set_style_border_width(box, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(box, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_pos(box, 10, 100);

    lv_obj_t *box2 = lv_obj_create(screen);
    lv_obj_set_size(box2, 40, 40);  // A little smaller

    lv_obj_set_style_bg_color(box2, lv_color_hex(0x0099FF), LV_PART_MAIN);
    lv_obj_set_style_border_width(box2, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(box2, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_pos(box2, 190, 160);
    
    // Create animations (slower and smoother)

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, box);
    lv_anim_set_values(&a, 10, 190);
    lv_anim_set_time(&a, 3000);      // 3 seconds, slower

    lv_anim_set_exec_cb(&a, anim_x_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_playback_time(&a, 3000);
    lv_anim_start(&a);

    lv_anim_t b;
    lv_anim_init(&b);
    lv_anim_set_var(&b, box2);
    lv_anim_set_values(&b, 190, 10);
    lv_anim_set_time(&b, 3000);      // 3 seconds, slower

    lv_anim_set_exec_cb(&b, anim_x_cb);
    lv_anim_set_path_cb(&b, lv_anim_path_ease_in_out);
    lv_anim_set_repeat_count(&b, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_playback_time(&b, 3000);
    lv_anim_start(&b);
}

/* If you need to support the touch screen, you can add the following code */
#ifdef ENABLE_TOUCH_INPUT

// Touch related variables

static lv_indev_drv_t g_indev_drv;
static lv_indev_t *g_indev = NULL;

/**
 *Touch to read the callback function
 */
static void touchpad_read_cb(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    (void)indev_drv;  // Avoid unused parameter warnings

    
    // The actual touch reading code should be implemented here
    // Sample framework:

    
    // bool touched = touch_is_pressed();
    // if (touched) {
    //     data->state = LV_INDEV_STATE_PRESSED;
    //     data->point.x = touch_get_x();
    //     data->point.y = touch_get_y();
    // } else {
    //     data->state = LV_INDEV_STATE_RELEASED;
    // }

    
    // Temporary code -should be replaced with real touch read when actually used

    data->state = LV_INDEV_STATE_RELEASED;
    data->point.x = 0;
    data->point.y = 0;
}

/**
 *Initialize the touch input device
 */
void lvgl_init_touchpad(void)
{
    // Initialize the touch driver

    lv_indev_drv_init(&g_indev_drv);
    g_indev_drv.type = LV_INDEV_TYPE_POINTER;
    g_indev_drv.read_cb = touchpad_read_cb;
    
    // Register a touch device

    g_indev = lv_indev_drv_register(&g_indev_drv);
}

#endif /* Enable touch input */