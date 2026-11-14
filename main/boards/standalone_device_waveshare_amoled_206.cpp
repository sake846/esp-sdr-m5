#include "standalone_device_waveshare_amoled_206.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <string.h>

#define PIN(n) (UINT64_C(1) << (n))

static esp_lcd_panel_io_handle_t display_io;
static SemaphoreHandle_t display_row_done;
static uint16_t display_row_pair[SCREEN_WIDTH * 2] __attribute__((aligned(4)));
static i2c_master_bus_handle_t board_i2c;
static i2c_master_dev_handle_t touch_device, pmu_device, rtc_device;
static bool touch_present, rtc_present, display_awake = true;
static unsigned touch_buttons;
static uint32_t touch_next_poll;
static unsigned watch_touch_events;
static bool touch_active, touch_valid, touch_swiped, touch_swipe_left;
static unsigned touch_start_x, touch_start_y, touch_last_x, touch_last_y;
static uint32_t touch_button_release_at;

enum {
    WATCH_TOUCH = 1, WATCH_TOUCH_LEFT = 4, WATCH_TOUCH_CENTER = 8,
    WATCH_TOUCH_RIGHT = 16, WATCH_TOUCH_TOP_LEFT = 32, WATCH_TOUCH_TOP_RIGHT = 64,
    WATCH_SWIPE_LEFT = 128, WATCH_SWIPE_RIGHT = 256,
};

static bool display_color_done(esp_lcd_panel_io_handle_t io,
                               esp_lcd_panel_io_event_data_t *event,
                               void *context) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)context, &woken);
    return woken == pdTRUE;
}

static esp_err_t display_command(uint8_t command, const uint8_t *parameters, size_t count) {
    uint32_t lcd_command = (0x02u << 24) | ((uint32_t)command << 8);
    return esp_lcd_panel_io_tx_param(display_io, lcd_command, parameters, count);
}

static void display_init(void) {
    spi_bus_config_t bus_config = {};
    bus_config.data0_io_num = GPIO_NUM_4;
    bus_config.data1_io_num = GPIO_NUM_5;
    bus_config.sclk_io_num = GPIO_NUM_11;
    bus_config.data2_io_num = GPIO_NUM_6;
    bus_config.data3_io_num = GPIO_NUM_7;
    bus_config.max_transfer_sz = SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(uint16_t);
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus_config, SPI_DMA_CH_AUTO));
    display_row_done = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(display_row_done ? ESP_OK : ESP_ERR_NO_MEM);

    esp_lcd_panel_io_spi_config_t io_config = {};
    io_config.cs_gpio_num = GPIO_NUM_12;
    io_config.dc_gpio_num = GPIO_NUM_NC;
    io_config.spi_mode = 0;
    io_config.pclk_hz = 40000000;
    io_config.trans_queue_depth = 2;
    io_config.on_color_trans_done = display_color_done;
    io_config.user_ctx = display_row_done;
    io_config.lcd_cmd_bits = 32;
    io_config.lcd_param_bits = 8;
    io_config.flags.quad_mode = true;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST,
                                              &io_config, &display_io));

    const gpio_config_t reset_config = {
        .pin_bit_mask = PIN(8),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&reset_config));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_8, 0));
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_8, 1));
    vTaskDelay(pdMS_TO_TICKS(150));

    const uint8_t madctl[] = {0x00};
    const uint8_t pixel_format[] = {0x55};
    const uint8_t c4[] = {0x80};
    const uint8_t te_line[] = {0x01, 0xD1};
    const uint8_t te[] = {0x00};
    const uint8_t control[] = {0x20};
    const uint8_t acl[] = {0xFF};
    const uint8_t zero_brightness[] = {0x00};
    const uint8_t columns[] = {0x00, 0x16, 0x01, 0xAF};
    const uint8_t rows[] = {0x00, 0x00, 0x01, 0xF5};

    ESP_ERROR_CHECK(display_command(0x36, madctl, sizeof(madctl)));
    ESP_ERROR_CHECK(display_command(0x3A, pixel_format, sizeof(pixel_format)));
    ESP_ERROR_CHECK(display_command(0x11, NULL, 0));
    vTaskDelay(pdMS_TO_TICKS(120));
    ESP_ERROR_CHECK(display_command(0xC4, c4, sizeof(c4)));
    ESP_ERROR_CHECK(display_command(0x44, te_line, sizeof(te_line)));
    ESP_ERROR_CHECK(display_command(0x35, te, sizeof(te)));
    ESP_ERROR_CHECK(display_command(0x53, control, sizeof(control)));
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_ERROR_CHECK(display_command(0x63, acl, sizeof(acl)));
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_ERROR_CHECK(display_command(0x51, zero_brightness, sizeof(zero_brightness)));
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_ERROR_CHECK(display_command(0x2A, columns, sizeof(columns)));
    ESP_ERROR_CHECK(display_command(0x2B, rows, sizeof(rows)));
    ESP_ERROR_CHECK(display_command(0x29, NULL, 0));
    vTaskDelay(pdMS_TO_TICKS(10));
    const uint8_t brightness[] = {128};
    ESP_ERROR_CHECK(display_command(0x51, brightness, sizeof(brightness)));
    display_awake = true;
}

void waveshare_amoled_206_motor_off(void) {
    esp_log_level_set("waveshare", ESP_LOG_INFO);
    const gpio_config_t config = {
        .pin_bit_mask = PIN(18),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_18, 0));
    ESP_LOGI("waveshare", "vibration motor disabled");
}

static void add_i2c_device(uint8_t address, i2c_master_dev_handle_t *device) {
    i2c_device_config_t config = {};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = address;
    config.scl_speed_hz = 400000;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(board_i2c, &config, device));
}

void waveshare_amoled_206_init(void) {
    waveshare_amoled_206_motor_off();

    gpio_config_t touch_reset_config = {};
    touch_reset_config.pin_bit_mask = PIN(9);
    touch_reset_config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&touch_reset_config));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_9, 0));
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_9, 1));
    vTaskDelay(pdMS_TO_TICKS(300));

    i2c_master_bus_config_t i2c_config = {};
    i2c_config.i2c_port = I2C_NUM_0;
    i2c_config.sda_io_num = GPIO_NUM_15;
    i2c_config.scl_io_num = GPIO_NUM_14;
    i2c_config.clk_source = I2C_CLK_SRC_DEFAULT;
    i2c_config.glitch_ignore_cnt = 7;
    i2c_config.flags.enable_internal_pullup = true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_config, &board_i2c));
    ESP_ERROR_CHECK(i2c_master_probe(board_i2c, 0x34, 20)); /* AXP2101 */
    ESP_LOGI("waveshare", "power manager ready");
    add_i2c_device(0x34, &pmu_device);
    if (i2c_master_probe(board_i2c, 0x51, 20) == ESP_OK) { /* PCF85063 */
        add_i2c_device(0x51, &rtc_device);
        rtc_present = true;
        const uint8_t control_reg = 0x00;
        uint8_t control;
        if (i2c_master_transmit_receive(rtc_device, &control_reg, 1, &control, 1, 20) == ESP_OK) {
            const uint8_t set_24_hour[] = {0x00, (uint8_t)(control & ~0x02)};
            if (i2c_master_transmit(rtc_device, set_24_hour, sizeof(set_24_hour), 20) != ESP_OK)
                ESP_LOGW("waveshare", "PCF85063 24-hour mode setup failed");
        }
        ESP_LOGI("waveshare", "PCF85063 RTC ready");
    } else {
        ESP_LOGW("waveshare", "PCF85063 RTC not detected; watch will have no time");
    }
    if (i2c_master_probe(board_i2c, 0x38, 20) == ESP_OK) { /* FT3168 */
        add_i2c_device(0x38, &touch_device);
        touch_present = true;
    } else {
        ESP_LOGW("waveshare", "FT3168 not detected; continuing without touch");
    }

    display_init();
    ESP_LOGI("waveshare", "display ready");
}

unsigned waveshare_amoled_206_buttons(void) {
    if (!touch_present) return 0;
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    if ((int32_t)(now - touch_next_poll) >= 0) {
        touch_next_poll = now + 10;
        const uint8_t reg = 0x02;
        uint8_t data[5];
        if (i2c_master_transmit_receive(touch_device, &reg, 1, data, sizeof(data), 10) != ESP_OK)
            return touch_buttons;
        const bool down = (data[0] & 0x0f) != 0;
        unsigned x = down ? ((data[1] & 0x0f) << 8) | data[2] : 0;
        unsigned y = down ? ((data[3] & 0x0f) << 8) | data[4] : 0;
        if (down && x >= SCREEN_WIDTH && x < SCREEN_HEIGHT && y < SCREEN_WIDTH) {
            unsigned swap = x;
            x = y;
            y = swap;
        }
        const bool valid = down && x < SCREEN_WIDTH && y < SCREEN_HEIGHT;
        touch_buttons = 0;

        if (down && !touch_active) {
            touch_active = true;
            touch_valid = valid;
            touch_swiped = false;
            watch_touch_events |= WATCH_TOUCH;
            if (valid) touch_start_x = touch_last_x = x, touch_start_y = touch_last_y = y;
        } else if (down && valid && touch_valid) {
            touch_last_x = x;
            touch_last_y = y;
            int dx = (int)x - (int)touch_start_x;
            int dy = (int)y - (int)touch_start_y;
            unsigned abs_dx = dx < 0 ? (unsigned)-dx : (unsigned)dx;
            unsigned abs_dy = dy < 0 ? (unsigned)-dy : (unsigned)dy;
            if (!touch_swiped && abs_dx >= 48 && abs_dx > abs_dy) {
                touch_swiped = true;
                touch_swipe_left = dx < 0;
            }
        } else if (!down && touch_active) {
            if (touch_valid) {
                int dx = (int)touch_last_x - (int)touch_start_x;
                int dy = (int)touch_last_y - (int)touch_start_y;
                unsigned abs_dx = dx < 0 ? (unsigned)-dx : (unsigned)dx;
                unsigned abs_dy = dy < 0 ? (unsigned)-dy : (unsigned)dy;
                if (touch_swiped || (abs_dx >= 48 && abs_dx > abs_dy)) {
                    bool swipe_left = touch_swiped ? touch_swipe_left : dx < 0;
                    watch_touch_events |= swipe_left ? WATCH_SWIPE_LEFT : WATCH_SWIPE_RIGHT;
                    touch_buttons = 0;
                } else {
                    watch_touch_events |= WATCH_TOUCH;
                    if (touch_start_y < 90) {
                        if (touch_start_x < SCREEN_WIDTH / 3) watch_touch_events |= WATCH_TOUCH_TOP_LEFT;
                        else if (touch_start_x >= SCREEN_WIDTH * 2 / 3)
                            watch_touch_events |= WATCH_TOUCH_TOP_RIGHT;
                    } else if (touch_start_y >= SCREEN_HEIGHT - LILYGO_FOOTER_HEIGHT) {
                        unsigned zone = touch_start_x * 3 / SCREEN_WIDTH;
                        watch_touch_events |= zone == 0 ? WATCH_TOUCH_LEFT :
                                              zone == 1 ? WATCH_TOUCH_CENTER : WATCH_TOUCH_RIGHT;
                        touch_buttons = 1u << (zone > 2 ? 2 : zone);
                        touch_button_release_at = now + 70;
                    }
                }
            }
            touch_active = touch_valid = touch_swiped = touch_swipe_left = false;
        } else if (!down && touch_buttons && (int32_t)(now - touch_button_release_at) >= 0) {
            touch_buttons = 0;
        }
    }
    return touch_buttons;
}

unsigned waveshare_amoled_206_watch_events(void) {
    unsigned events = watch_touch_events;
    watch_touch_events = 0;
    return events;
}

static unsigned rtc_bcd(uint8_t value) {
    return (value >> 4) * 10 + (value & 0x0f);
}

static bool rtc_valid_bcd(uint8_t value, uint8_t tens_mask, unsigned max_tens) {
    return (value & 0x0f) <= 9 && ((value & tens_mask) >> 4) <= max_tens;
}

static uint8_t rtc_to_bcd(unsigned value) {
    return (uint8_t)((value / 10) << 4 | value % 10);
}

static unsigned rtc_days_in_month(unsigned year, unsigned month) {
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    if (month == 2 && year % 4 == 0) return 29;
    return days[month - 1];
}

static bool rtc_valid_datetime(unsigned year, unsigned month, unsigned day,
                               unsigned hour, unsigned minute, unsigned second) {
    unsigned max_day = rtc_days_in_month(year, month);
    return year >= 2000 && year <= 2099 && max_day && day >= 1 && day <= max_day &&
           hour < 24 && minute < 60 && second < 60;
}

static unsigned rtc_weekday(unsigned year, unsigned month, unsigned day) {
    static const unsigned offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    year -= month < 3;
    return (year + year / 4 - year / 100 + year / 400 + offsets[month - 1] + day) % 7;
}

bool waveshare_amoled_206_watch_read_datetime(unsigned *year, unsigned *month, unsigned *day,
                                                unsigned *hour, unsigned *minute, unsigned *second,
                                                unsigned *weekday) {
    if (!rtc_present) return false;
    const uint8_t reg = 0x04;
    uint8_t data[7];
    esp_err_t result = i2c_master_transmit_receive(rtc_device, &reg, 1, data, sizeof(data), 20);
    if (result != ESP_OK || (data[0] & 0x80) || (data[4] & 0xf8) || (data[5] & 0xe0)) return false;
    if (!rtc_valid_bcd(data[0] & 0x7f, 0x70, 5) || !rtc_valid_bcd(data[1] & 0x7f, 0x70, 5) ||
        !rtc_valid_bcd(data[2] & 0x3f, 0x30, 2) || !rtc_valid_bcd(data[3] & 0x3f, 0x30, 3) ||
        !rtc_valid_bcd(data[5] & 0x1f, 0x10, 1) || !rtc_valid_bcd(data[6], 0xf0, 9)) return false;
    unsigned sec = rtc_bcd(data[0] & 0x7f), min = rtc_bcd(data[1] & 0x7f);
    unsigned hrs = rtc_bcd(data[2] & 0x3f), date = rtc_bcd(data[3] & 0x3f);
    unsigned weekday_value = data[4] & 0x07, mon = rtc_bcd(data[5] & 0x1f);
    unsigned full_year = 2000 + rtc_bcd(data[6]);
    if (weekday_value > 6 || !rtc_valid_datetime(full_year, mon, date, hrs, min, sec)) return false;
    *year = full_year;
    *month = mon;
    *day = date;
    *hour = hrs;
    *minute = min;
    *second = sec;
    if (weekday) *weekday = weekday_value;
    return true;
}

bool waveshare_amoled_206_watch_write_datetime(unsigned year, unsigned month, unsigned day,
                                                 unsigned hour, unsigned minute, unsigned second) {
    if (!rtc_present || !rtc_valid_datetime(year, month, day, hour, minute, second)) return false;
    const uint8_t data[] = {
        0x04, rtc_to_bcd(second), rtc_to_bcd(minute), rtc_to_bcd(hour), rtc_to_bcd(day),
        (uint8_t)rtc_weekday(year, month, day), rtc_to_bcd(month), rtc_to_bcd(year % 100),
    };
    return i2c_master_transmit(rtc_device, data, sizeof(data), 20) == ESP_OK;
}

void waveshare_amoled_206_watch_display(bool awake) {
    if (display_awake == awake) return;
    if (awake) {
        ESP_ERROR_CHECK(display_command(0x11, NULL, 0));
        vTaskDelay(pdMS_TO_TICKS(120));
        ESP_ERROR_CHECK(display_command(0x29, NULL, 0));
        const uint8_t brightness[] = {128};
        ESP_ERROR_CHECK(display_command(0x51, brightness, sizeof(brightness)));
    } else {
        ESP_ERROR_CHECK(display_command(0x28, NULL, 0));
        ESP_ERROR_CHECK(display_command(0x10, NULL, 0));
    }
    display_awake = awake;
}

void waveshare_amoled_206_row(unsigned y, const uint16_t *pixels) {
    if ((y & 1u) == 0) {
        memcpy(display_row_pair, pixels, SCREEN_WIDTH * sizeof(*pixels));
        return;
    }
    memcpy(display_row_pair + SCREEN_WIDTH, pixels, SCREEN_WIDTH * sizeof(*pixels));

    const uint8_t columns[] = {0x00, 0x16, 0x01, 0xAF};
    const uint8_t rows[] = {(uint8_t)((y - 1) >> 8), (uint8_t)(y - 1),
                            (uint8_t)(y >> 8), (uint8_t)y};
    const uint32_t ram_write = (0x32u << 24) | (0x2Cu << 8);
    ESP_ERROR_CHECK(display_command(0x2A, columns, sizeof(columns)));
    ESP_ERROR_CHECK(display_command(0x2B, rows, sizeof(rows)));
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(display_io, ram_write, display_row_pair,
                                               sizeof(display_row_pair)));
    ESP_ERROR_CHECK(xSemaphoreTake(display_row_done, portMAX_DELAY) == pdTRUE ? ESP_OK : ESP_FAIL);
}

void waveshare_amoled_206_flush(void) {
    static bool first_frame_logged;
    if (!first_frame_logged) {
        first_frame_logged = true;
        ESP_LOGI("waveshare", "first display frame flushed");
    }
}

void waveshare_amoled_206_power_off(void) {
    const uint8_t shutdown[] = {0x10, 0x01};
    (void)i2c_master_transmit(pmu_device, shutdown, sizeof(shutdown), 20);
    vTaskDelay(pdMS_TO_TICKS(100));
    esp_deep_sleep_start();
}
