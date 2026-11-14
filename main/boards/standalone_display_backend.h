#pragma once
#include <stdbool.h>
#include <stdint.h>

#if CONFIG_ESP_SDR_M5STACK_BASIC && CONFIG_ESP_SDR_M5STACK_LCD_ILI9341
#include "standalone_device_m5stack_basic_ili9341.h"
static inline void standalone_display_backend_init(void) {
    standalone_device_m5stack_basic_ili9341_init();
}
static inline unsigned standalone_display_backend_buttons(void) {
    return standalone_device_m5stack_basic_ili9341_buttons();
}
static inline int standalone_display_backend_encoder(void) { return 0; }
static inline void standalone_display_backend_row(unsigned y, const uint16_t *pixels) {
    standalone_device_m5stack_basic_ili9341_row(y, pixels);
}
static inline void standalone_display_backend_flush(void) {
    standalone_device_m5stack_basic_ili9341_flush();
}
static inline void standalone_display_backend_power_off(void) {
    standalone_device_m5stack_basic_ili9341_power_off();
}
#elif CONFIG_ESP_SDR_M5STACK
#include "standalone_device_m5stack.h"
static inline void standalone_display_backend_init(void) {
    m5stack_device_adapter_init();
}
static inline unsigned standalone_display_backend_buttons(void) {
    return m5stack_device_adapter_buttons();
}
static inline int standalone_display_backend_encoder(void) {
    return m5stack_device_adapter_encoder();
}
static inline void standalone_display_backend_row(unsigned y, const uint16_t *pixels) {
    m5stack_device_adapter_row(y, pixels);
}
static inline void standalone_display_backend_flush(void) {
    m5stack_device_adapter_flush();
}
static inline void standalone_display_backend_power_off(void) {
    m5stack_device_adapter_power_off();
}
#elif CONFIG_ESP_SDR_WAVESHARE_AMOLED_206
#include "standalone_device_waveshare_amoled_206.h"
static inline void standalone_display_backend_init(void) {
    waveshare_amoled_206_init();
}
static inline unsigned standalone_display_backend_buttons(void) {
    return waveshare_amoled_206_buttons();
}
static inline int standalone_display_backend_encoder(void) { return 0; }
static inline void standalone_display_backend_row(unsigned y, const uint16_t *pixels) {
    waveshare_amoled_206_row(y, pixels);
}
static inline void standalone_display_backend_flush(void) {
    waveshare_amoled_206_flush();
}
static inline void standalone_display_backend_power_off(void) {
    waveshare_amoled_206_power_off();
}
static inline unsigned standalone_display_backend_watch_events(void) {
    return waveshare_amoled_206_watch_events();
}
static inline bool standalone_display_backend_watch_read_datetime(unsigned *year, unsigned *month, unsigned *day,
        unsigned *hour, unsigned *minute, unsigned *second, unsigned *weekday) {
    return waveshare_amoled_206_watch_read_datetime(year, month, day, hour, minute, second, weekday);
}
static inline bool standalone_display_backend_watch_write_datetime(unsigned year, unsigned month, unsigned day,
        unsigned hour, unsigned minute, unsigned second) {
    return waveshare_amoled_206_watch_write_datetime(year, month, day, hour, minute, second);
}
static inline void standalone_display_backend_watch_display(bool awake) {
    waveshare_amoled_206_watch_display(awake);
}
static inline void standalone_display_backend_watch_sleep(void) {
    waveshare_amoled_206_watch_display(false);
}
#elif CONFIG_ESP_SDR_LILYGO || CONFIG_ESP_SDR_ATS_MINI
#include "standalone_device_lilygo_ats_mini.h"
static inline void standalone_display_backend_init(void) {
    standalone_device_lilygo_ats_mini_init();
}
static inline unsigned standalone_display_backend_buttons(void) { return 0; }
static inline int standalone_display_backend_encoder(void) { return 0; }
static inline void standalone_display_backend_row(unsigned y, const uint16_t *pixels) {
    standalone_device_lilygo_ats_mini_display_row(y, pixels);
}
static inline void standalone_display_backend_flush(void) {
    standalone_device_lilygo_ats_mini_display_flush();
}
static inline void standalone_display_backend_power_off(void) {
    standalone_device_lilygo_ats_mini_power_off();
}
#if CONFIG_ESP_SDR_LILYGO_T_WATCH_S3 || CONFIG_ESP_SDR_LILYGO_T_WATCH_2020
static inline unsigned standalone_display_backend_watch_events(void) {
    return standalone_device_lilygo_ats_mini_watch_events();
}
static inline bool standalone_display_backend_watch_read_datetime(unsigned *year, unsigned *month, unsigned *day,
        unsigned *hour, unsigned *minute, unsigned *second, unsigned *weekday) {
    return standalone_device_lilygo_ats_mini_watch_read_datetime(year, month, day, hour, minute, second, weekday);
}
static inline bool standalone_display_backend_watch_write_datetime(unsigned year, unsigned month, unsigned day,
        unsigned hour, unsigned minute, unsigned second) {
    return standalone_device_lilygo_ats_mini_watch_write_datetime(year, month, day, hour, minute, second);
}
static inline void standalone_display_backend_watch_display(bool awake) {
    standalone_device_lilygo_ats_mini_watch_display(awake);
}
static inline void standalone_display_backend_watch_sleep(void) {
    standalone_device_lilygo_ats_mini_watch_sleep();
}
#endif
#else
#error Select a standalone display device
#endif
