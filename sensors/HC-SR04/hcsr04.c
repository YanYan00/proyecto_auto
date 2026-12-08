#include <stdio.h>
#include <stdlib.h>

#define TRIG_PIN 17
#define ECHO_PIN 21
#define ULTRASONIC_TIMEOUT_US        30000

static float read_ultrasonic_cm(){
    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);
    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_PIN, 0);

    int64_t wait_start = esp_timer_get_time();
    while (!gpio_get_level(ECHO_PIN)) {
        if ((esp_timer_get_time() - wait_start) > ULTRASONIC_TIMEOUT_US) {
            return -1.0f;
        }
    }

    int64_t echo_start = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN)) {
        if ((esp_timer_get_time() - echo_start) > ULTRASONIC_TIMEOUT_US) {
            return -1.0f;
        }
    }
    int64_t echo_end = esp_timer_get_time();

    return ((echo_end - echo_start) * 0.0343f) / 2.0f;
}