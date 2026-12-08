#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "driver/mcpwm_prelude.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"

#define MOTOR_MIN_PULSEWIDTH_US 10000 // 50% de potencia
#define MOTOR_MAX_PULSEWIDTH_US 19000 // 95% de potencia
#define MOTOR_MIN_DEGREE        -90
#define MOTOR_MAX_DEGREE        90

#define MOTOR_PULSE_GPIO             14       // Pin conectado a ENA
#define MOTOR_PULSE_GPIOB            25      // Pin conectado a ENB
#define MOTOR_TIMEBASE_RESOLUTION_HZ 1000000
#define MOTOR_TIMEBASE_PERIOD        20000

#define MOTOR_IN1_GPIO               26
#define MOTOR_IN2_GPIO               27
#define MOTOR_IN3_GPIO               32
#define MOTOR_IN4_GPIO               33

static inline uint32_t example_angle_to_compare(int angle)
{
    return (angle - MOTOR_MIN_DEGREE) * (MOTOR_MAX_PULSEWIDTH_US - MOTOR_MIN_PULSEWIDTH_US) / (MOTOR_MAX_DEGREE - MOTOR_MIN_DEGREE) + MOTOR_MIN_PULSEWIDTH_US;
}

#define I2C_MASTER_SDA_IO           23
#define I2C_MASTER_SCL_IO           22
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          100000
#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

static bool encendido = true;

static bool example_timer_on_alarm_cb(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx) {
    encendido = !encendido;
    gpio_set_level(LED_BUILTIN, encendido);
    return false; 
}


static esp_err_t i2c_master_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) return err;
    return i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}