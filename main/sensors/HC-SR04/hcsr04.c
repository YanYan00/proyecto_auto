#include "hcsr04.h"
#include "fsm_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
#include "esp_err.h"

static const char *TAG = "HCSR04";

/*void hcsr04_init(void) {
    gpio_reset_pin(TRIG_PIN);
    gpio_set_direction(TRIG_PIN, GPIO_MODE_OUTPUT);

    gpio_reset_pin(ECHO_PIN);
    gpio_set_direction(ECHO_PIN, GPIO_MODE_INPUT);
}*/

void hcsr04_init(void) {
    ESP_ERROR_CHECK(gpio_reset_pin(TRIG_PIN));
    ESP_ERROR_CHECK(gpio_set_direction(TRIG_PIN, GPIO_MODE_INPUT_OUTPUT));

    ESP_ERROR_CHECK(gpio_reset_pin(ECHO_PIN));
    ESP_ERROR_CHECK(gpio_set_direction(ECHO_PIN, GPIO_MODE_INPUT));

    ESP_ERROR_CHECK(gpio_set_level(TRIG_PIN, 0));

    ESP_LOGI(TAG, "TRIG GPIO: %d", TRIG_PIN);
    ESP_LOGI(TAG, "ECHO GPIO: %d", ECHO_PIN);
    ESP_LOGI(TAG, "Sensor inicializado correctamente");
}

/*float read_ultrasonic_cm(void) {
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
}*/

float read_ultrasonic_cm(void) {
    ESP_LOGI(TAG, "ECHO inicial: %d", gpio_get_level(ECHO_PIN));

    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);

    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);

    int trig_level = gpio_get_level(TRIG_PIN);

    gpio_set_level(TRIG_PIN, 0);

    int64_t wait_start = esp_timer_get_time();

    while (!gpio_get_level(ECHO_PIN)) {
        if ((esp_timer_get_time() - wait_start) > ULTRASONIC_TIMEOUT_US) {
            ESP_LOGW(TAG, "TRIG: %d | ECHO nunca subio", trig_level);
            return -1.0f;
        }
    }

    int64_t echo_start = esp_timer_get_time();

    while (gpio_get_level(ECHO_PIN)) {
        if ((esp_timer_get_time() - echo_start) > ULTRASONIC_TIMEOUT_US) {
            ESP_LOGW(TAG, "TRIG: %d | ECHO nunca bajo", trig_level);
            return -1.0f;
        }
    }

    int64_t echo_end = esp_timer_get_time();

    ESP_LOGI(TAG, "TRIG: %d | Pulso ECHO: %lld us",
             trig_level, (long long)(echo_end - echo_start));

    return ((echo_end - echo_start) * 0.0343f) / 2.0f;
}

void task_sensors(void *args) {
    while (1) {
        float road_state = read_ultrasonic_cm();
        eEvent ev;

        if (road_state < 0) {
            ESP_LOGW(TAG, "Sin lectura valida (-1.0 cm) - Zona ciega o timeout");
        } else {
            ESP_LOGI(TAG, "Distancia: %.2f cm", road_state);

            if (road_state <= 20.0f) {
                ev = EV_OBSTACLE_DETECTED;
                xQueueSend(queue_events, &ev, 0);
            } else {
                ev = EV_PATH_CLEAR;
                xQueueSend(queue_events, &ev, 0);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}