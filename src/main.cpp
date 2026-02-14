/**
 * @file main.cpp
 * @brief Main entry point for the CrowPanel ESP32-S3 LVGL demo.
 * @author Gerhard de Biasio (GdB-SW) with the help of Gemini AI, based on original code by Elecrow.
 * @date 2026-02-14
 *
 * This file initializes the LovyanGFX display driver, LVGL graphics library,
 * and touch input for the CrowPanel ESP32-S3 5.0" display.
 *
 * The GUI is very basic and only used for demonstration purpose.
 * It is created with EEZ-Studio.
 */

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

#include <lvgl.h>

#include "ui/ui.h"
#include "ui/screens.h"
#include "ui/actions.h"
#include "display_config.h"
#include "touch.h"

#define TFT_BL 2                ///< GPIO that drives the Backlight

/* Global Variables */
LGFX lcd;                       ///< Instance of the LGFX display driver
SPIClass& spi = SPI;            ///< Reference to the SPI object

/**
 * @brief LVGL draw buffer.
 *
 * Buffer used for partial rendering. Size is 1/10th of the screen size.
 */
static lv_color_t disp_draw_buf[800 * 480 / 10];

/* Function Prototypes */
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map);
void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data);
void ui_hello_world(void);

/* Functions */

/**
 * @brief Display flushing callback for LVGL.
 *
 * This function copies the rendered image from LVGL's buffer to the display.
 *
 * @param disp Pointer to the display driver.
 * @param area Area to be updated.
 * @param px_map Pointer to the pixel data.
 */
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

#if (LV_COLOR_16_SWAP != 0)
    lcd.pushImageDMA(area->x1, area->y1, w, h, (lgfx::rgb565_t*)px_map);
#else
    lcd.pushImageDMA(area->x1, area->y1, w, h, (lgfx::rgb565_t*)px_map);
#endif

    lv_display_flush_ready(disp);
}

/**
 * @brief Input device read callback for LVGL.
 *
 * This function reads touch coordinates from the touch panel driver.
 *
 * @param indev Pointer to the input device driver.
 * @param data Pointer to the data structure to store input state and coordinates.
 */
void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    if (touch_has_signal())
    {
        if (touch_touched())
        {
            data->state = LV_INDEV_STATE_PR;

            /*Set the coordinates*/
            data->point.x = touch_last_x;
            data->point.y = touch_last_y;
            Serial.print("Data x :");
            Serial.println(touch_last_x);

            Serial.print("Data y :");
            Serial.println(touch_last_y);
        }
        else if (touch_released())
        {
            data->state = LV_INDEV_STATE_REL;
        }
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
    delay(15);
}

/**
 * @brief Initialize LVGL display and input drivers.
 *
 * Configures the display driver with the draw buffer and flush callback.
 * Configures the input driver (touchpad) with the read callback.
 *
 * @return true on success, false otherwise.
 */
bool el_init()
{
    /* Initialize the display driver */
    lv_display_t *disp = lv_display_create(lcd.width(), lcd.height());
    lv_display_set_flush_cb(disp, my_disp_flush);
    lv_display_set_buffers(disp, disp_draw_buf, NULL, sizeof(disp_draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

    /* Initialize the input device driver */
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    /* switch on the displays backlight */
    #ifdef TFT_BL
        pinMode(TFT_BL, OUTPUT);
        digitalWrite(TFT_BL, HIGH);
    #endif

    return true;
}

/**
 * @brief Action to perform when the button is clicked.
 *
 * Toggles the visibility of two labels (lbl_hello01 and lbl_hello02).
 *
 * @param e Pointer to the LVGL event structure.
 */
void action_on_button_clicked(lv_event_t *e)
{
    static bool toggle = true;
    
    toggle = !toggle;

    if( toggle ) {
        // If toggled, show the first label and hide the second.
        lv_obj_clear_flag(objects.lbl_hello01, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(objects.lbl_hello02, LV_OBJ_FLAG_HIDDEN);
    } else {
        // If not toggled, hide the first label and show the second.
        lv_obj_add_flag(objects.lbl_hello01, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(objects.lbl_hello02, LV_OBJ_FLAG_HIDDEN);
    }
}

/**
 * @brief Creates a simple "Hello, world!" label on the screen.
 *        This function demonstrates how to create a basic UI element using LVGL.
 *        It creates a label object, sets its text, and centers it on the screen.
 */
void ui_hello_world(void)
{
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "Hello, world!");
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
}

/**
 * @brief Arduino setup function.
 *
 * Initializes serial communication, I2C, GPIO, display, LVGL, touch, and UI.
 */
void setup()
{
    Serial.begin( 115200 );
    delay( 1000 );
    Serial.println("LVGL 9.x Widgets Demo");

    /* I2C */
    Wire.begin( 19, 20 );

    // Init Display and lvgl
    lcd.begin();
    lcd.fillScreen(TFT_BLACK);
    delay( 200 );

    lv_init();
    delay( 100 );
    touch_init();
    el_init();
    ui_init();

    lv_timer_handler();

    Serial.println("Setup done");
}

/**
 * @brief Arduino loop function.
 *
 * Handles LVGL tasks and timing.
 */
void loop()
{
    lv_timer_handler(); /* let the GUI do its work */
    delay( 10 );
    lv_tick_inc( 10 );
}