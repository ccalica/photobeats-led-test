/**
 * PhotoBeats LED Test Firmware
 *
 * Tests LED control for brainwave entrainment using ESP32-C6 and SK6812/WS2812B LEDs.
 *
 * Hardware:
 * - ESP32-C6 (Seeed Studio XIAO ESP32C6)
 * - SK6812 RGBW or WS2812B LEDs (6 LEDs: 3 per eye)
 * - 74AHCT125 level shifter (3.3V to 5V)
 * - 1000µF capacitor on LED power
 * - 330Ω resistor on data line
 *
 * GPIO Connections:
 * - GPIO8: LED Data Out (via level shifter)
 */

#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "photobeats";

// Hardware configuration
#define LED_STRIP_GPIO      8       // GPIO pin for LED data
#define LED_STRIP_COUNT     6       // Total LEDs (3 per eye)
#define LED_STRIP_RMT_RES   (10 * 1000 * 1000)  // 10MHz RMT resolution

// LED strip handle
led_strip_handle_t led_strip;

/**
 * Configure LED strip using RMT peripheral
 */
void configure_led_strip(void)
{
    // LED strip configuration (WS2812B/SK6812)
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_STRIP_GPIO,
        .max_leds = LED_STRIP_COUNT,
        .led_pixel_format = LED_PIXEL_FORMAT_GRB,    // WS2812B uses GRB order
        // For SK6812 RGBW, use: LED_PIXEL_FORMAT_GRBW
        .led_model = LED_MODEL_WS2812,
        .flags.invert_out = false,
    };

    // RMT peripheral configuration for ESP32-C6
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = LED_STRIP_RMT_RES,
        .flags.with_dma = false,  // ESP32-C6 does NOT support DMA
    };

    // Create RMT device
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    ESP_LOGI(TAG, "LED strip initialized on GPIO%d with %d LEDs", LED_STRIP_GPIO, LED_STRIP_COUNT);
}

/**
 * Test 1: Basic color test - cycles through R, G, B on all LEDs
 */
void test_basic_colors(void)
{
    ESP_LOGI(TAG, "Test 1: Basic color test");

    const uint8_t brightness = 20;  // Low brightness for safety

    // Red
    ESP_LOGI(TAG, "  Red");
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        led_strip_set_pixel(led_strip, i, brightness, 0, 0);
    }
    led_strip_refresh(led_strip);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Green
    ESP_LOGI(TAG, "  Green");
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        led_strip_set_pixel(led_strip, i, 0, brightness, 0);
    }
    led_strip_refresh(led_strip);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Blue
    ESP_LOGI(TAG, "  Blue");
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        led_strip_set_pixel(led_strip, i, 0, 0, brightness);
    }
    led_strip_refresh(led_strip);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Clear
    led_strip_clear(led_strip);
    ESP_LOGI(TAG, "  Done");
}

/**
 * Test 2: Square wave flicker at target frequency
 * Simulates brainwave entrainment with on/off pattern
 */
void test_square_wave(float frequency_hz, uint32_t duration_sec)
{
    ESP_LOGI(TAG, "Test 2: Square wave at %.1f Hz for %lu seconds", frequency_hz, duration_sec);

    const uint8_t brightness = 30;  // Low brightness
    const uint32_t half_period_ms = (uint32_t)(500.0f / frequency_hz);
    const uint32_t iterations = (duration_sec * 1000) / (half_period_ms * 2);

    for (uint32_t i = 0; i < iterations; i++) {
        // LED on (green for safety)
        for (int j = 0; j < LED_STRIP_COUNT; j++) {
            led_strip_set_pixel(led_strip, j, 0, brightness, 0);
        }
        led_strip_refresh(led_strip);
        vTaskDelay(pdMS_TO_TICKS(half_period_ms));

        // LED off
        led_strip_clear(led_strip);
        vTaskDelay(pdMS_TO_TICKS(half_period_ms));
    }

    ESP_LOGI(TAG, "  Done");
}

/**
 * Test 3: Sine wave modulation
 * Smooth brightness variation for gentler entrainment
 */
void test_sine_wave(float frequency_hz, uint32_t duration_sec)
{
    ESP_LOGI(TAG, "Test 3: Sine wave at %.1f Hz for %lu seconds", frequency_hz, duration_sec);

    const float TWO_PI = 6.28318530718f;
    const uint8_t max_brightness = 100;
    float phase = 0.0f;

    TickType_t start_time = xTaskGetTickCount();
    TickType_t last_wake_time = start_time;
    const TickType_t update_interval = pdMS_TO_TICKS(1);  // 1ms updates for smooth sine

    while ((xTaskGetTickCount() - start_time) < pdMS_TO_TICKS(duration_sec * 1000)) {
        // Update phase
        float dt = 0.001f;  // 1ms
        phase += TWO_PI * frequency_hz * dt;
        if (phase > TWO_PI) phase -= TWO_PI;

        // Calculate sine wave brightness (0-max_brightness)
        uint8_t brightness = (uint8_t)((sinf(phase) + 1.0f) * (max_brightness / 2.0f));

        // Apply to all LEDs (green)
        for (int i = 0; i < LED_STRIP_COUNT; i++) {
            led_strip_set_pixel(led_strip, i, 0, brightness, 0);
        }
        led_strip_refresh(led_strip);

        vTaskDelayUntil(&last_wake_time, update_interval);
    }

    led_strip_clear(led_strip);
    ESP_LOGI(TAG, "  Done");
}

/**
 * Test 4: Frequency ramping (sleep induction simulation)
 * Gradually reduces frequency from alpha (8Hz) to delta (1Hz)
 */
void test_frequency_ramp(float start_freq, float end_freq, uint32_t duration_sec)
{
    ESP_LOGI(TAG, "Test 4: Frequency ramp from %.1f Hz to %.1f Hz over %lu seconds",
             start_freq, end_freq, duration_sec);

    const float TWO_PI = 6.28318530718f;
    const uint8_t max_brightness = 80;
    float phase = 0.0f;

    TickType_t start_time = xTaskGetTickCount();
    TickType_t last_wake_time = start_time;
    const TickType_t update_interval = pdMS_TO_TICKS(10);  // 10ms updates

    while ((xTaskGetTickCount() - start_time) < pdMS_TO_TICKS(duration_sec * 1000)) {
        // Calculate progress (0.0 to 1.0)
        uint32_t elapsed_ms = (xTaskGetTickCount() - start_time) * portTICK_PERIOD_MS;
        float progress = (float)elapsed_ms / (float)(duration_sec * 1000);
        if (progress > 1.0f) progress = 1.0f;

        // Calculate current frequency (linear ramp)
        float current_freq = start_freq - (progress * (start_freq - end_freq));

        // Update phase at current frequency
        float dt = 0.01f;  // 10ms
        phase += TWO_PI * current_freq * dt;
        if (phase > TWO_PI) phase -= TWO_PI;

        // Apply sine wave
        uint8_t brightness = (uint8_t)((sinf(phase) + 1.0f) * (max_brightness / 2.0f));
        for (int i = 0; i < LED_STRIP_COUNT; i++) {
            led_strip_set_pixel(led_strip, i, 0, brightness, 0);
        }
        led_strip_refresh(led_strip);

        // Log progress every 5 seconds
        static uint32_t last_log_sec = 0;
        uint32_t current_sec = elapsed_ms / 1000;
        if (current_sec >= last_log_sec + 5) {
            ESP_LOGI(TAG, "  Progress: %lu/%lu sec, Frequency: %.2f Hz",
                     current_sec, duration_sec, current_freq);
            last_log_sec = current_sec;
        }

        vTaskDelayUntil(&last_wake_time, update_interval);
    }

    led_strip_clear(led_strip);
    ESP_LOGI(TAG, "  Done");
}

/**
 * Test 5: Independent eye control
 * Tests controlling left and right eye LEDs separately
 */
void test_independent_eyes(void)
{
    ESP_LOGI(TAG, "Test 5: Independent eye control");

    const uint8_t brightness = 40;

    // Left eye only (LEDs 0-2) - Green
    ESP_LOGI(TAG, "  Left eye (green)");
    for (int i = 0; i < 3; i++) {
        led_strip_set_pixel(led_strip, i, 0, brightness, 0);
    }
    for (int i = 3; i < 6; i++) {
        led_strip_set_pixel(led_strip, i, 0, 0, 0);
    }
    led_strip_refresh(led_strip);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Right eye only (LEDs 3-5) - Blue
    ESP_LOGI(TAG, "  Right eye (blue)");
    for (int i = 0; i < 3; i++) {
        led_strip_set_pixel(led_strip, i, 0, 0, 0);
    }
    for (int i = 3; i < 6; i++) {
        led_strip_set_pixel(led_strip, i, 0, 0, brightness);
    }
    led_strip_refresh(led_strip);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Both eyes, different colors
    ESP_LOGI(TAG, "  Both eyes (left=green, right=blue)");
    for (int i = 0; i < 3; i++) {
        led_strip_set_pixel(led_strip, i, 0, brightness, 0);
    }
    for (int i = 3; i < 6; i++) {
        led_strip_set_pixel(led_strip, i, 0, 0, brightness);
    }
    led_strip_refresh(led_strip);
    vTaskDelay(pdMS_TO_TICKS(2000));

    led_strip_clear(led_strip);
    ESP_LOGI(TAG, "  Done");
}

/**
 * Test 6: Measure LED refresh timing
 * Useful for understanding performance constraints
 */
void test_refresh_timing(void)
{
    ESP_LOGI(TAG, "Test 6: LED refresh timing test");

    // Set all LEDs to green
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        led_strip_set_pixel(led_strip, i, 0, 50, 0);
    }

    // Measure refresh time
    const int num_samples = 100;
    int64_t total_time = 0;

    for (int i = 0; i < num_samples; i++) {
        int64_t start = esp_timer_get_time();
        led_strip_refresh(led_strip);
        int64_t duration = esp_timer_get_time() - start;
        total_time += duration;
    }

    int64_t avg_time = total_time / num_samples;
    float max_refresh_rate = 1000000.0f / (float)avg_time;

    ESP_LOGI(TAG, "  Average refresh time: %lld µs", avg_time);
    ESP_LOGI(TAG, "  Maximum refresh rate: %.1f Hz", max_refresh_rate);

    led_strip_clear(led_strip);
    ESP_LOGI(TAG, "  Done");
}

/**
 * Main application entry point
 */
void app_main(void)
{
    ESP_LOGI(TAG, "PhotoBeats LED Test Starting...");
    ESP_LOGI(TAG, "Hardware: ESP32-C6, %d LEDs on GPIO%d", LED_STRIP_COUNT, LED_STRIP_GPIO);

    // Initialize LED strip
    configure_led_strip();

    // Clear all LEDs
    ESP_ERROR_CHECK(led_strip_clear(led_strip));

    ESP_LOGI(TAG, "Starting LED tests in 3 seconds...");
    vTaskDelay(pdMS_TO_TICKS(3000));

    // Run test suite
    ESP_LOGI(TAG, "=== LED Test Suite ===");

    // Test 1: Basic colors
    test_basic_colors();
    vTaskDelay(pdMS_TO_TICKS(1000));

    // Test 2: Square wave at 10Hz (alpha frequency)
    test_square_wave(10.0f, 10);
    vTaskDelay(pdMS_TO_TICKS(1000));

    // Test 3: Sine wave at 10Hz
    test_sine_wave(10.0f, 10);
    vTaskDelay(pdMS_TO_TICKS(1000));

    // Test 4: Frequency ramp (alpha to delta)
    test_frequency_ramp(8.0f, 1.0f, 30);
    vTaskDelay(pdMS_TO_TICKS(1000));

    // Test 5: Independent eye control
    test_independent_eyes();
    vTaskDelay(pdMS_TO_TICKS(1000));

    // Test 6: Refresh timing
    test_refresh_timing();

    ESP_LOGI(TAG, "=== All tests complete ===");
    ESP_LOGI(TAG, "System will now idle. Reset to run tests again.");

    // Idle
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
