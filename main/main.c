#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/gptimer.h"
#include "SparkFunLSM9DS1.h"
#include "esp_log.h"
#include "driver/mcpwm_prelude.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"

static const char *TAG = "example";

// Please consult the datasheet of your servo before changing the following parameters
#define SERVO_MIN_PULSEWIDTH_US 10000 // 50% de potencia
#define SERVO_MAX_PULSEWIDTH_US 19000 // 95% de potencia
#define SERVO_MIN_DEGREE        -90
#define SERVO_MAX_DEGREE        90

#define SERVO_PULSE_GPIO             14       // Pin conectado a ENA
#define SERVO_TIMEBASE_RESOLUTION_HZ 1000000
#define SERVO_TIMEBASE_PERIOD        20000

#define MOTOR_IN1_GPIO               26
#define MOTOR_IN2_GPIO               27
#define TRIG_PIN 21
#define ECHO_PIN 17
static inline uint32_t example_angle_to_compare(int angle)
{
    return (angle - SERVO_MIN_DEGREE) * (SERVO_MAX_PULSEWIDTH_US - SERVO_MIN_PULSEWIDTH_US) / (SERVO_MAX_DEGREE - SERVO_MIN_DEGREE) + SERVO_MIN_PULSEWIDTH_US;
}
#define SOUND_SPEED 0.034
#define CM_TO_INCH 0.393701
#define I2C_MASTER_SDA_IO           23
#define I2C_MASTER_SCL_IO           22
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          100000
#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif



/*********
  Rui Santos
  Complete project details at https://RandomNerdTutorials.com/esp32-hc-sr04-ultrasonic-arduino/
  
  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files.
  
  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.
*********/


//define sound speed in cm/uS

long duration;
float distanceCm;
float distanceInch;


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


void app_main(void) 
{
    printf("\n=== INICIALIZANDO SENSOR LSM9DS1 (9DOF) ===\n");

    gpio_reset_pin(LED_BUILTIN);
    gpio_set_direction(LED_BUILTIN, GPIO_MODE_OUTPUT);

    gptimer_handle_t gptimer = NULL;
    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT, // Select the default clock source
        .direction = GPTIMER_COUNT_UP,      // Counting direction is up
        .resolution_hz = 1 * 1000 * 1000,   // Resolution is 1 MHz, i.e., 1 tick equals 1 microsecond
    };
    // Create a timer instance
    ESP_ERROR_CHECK(gptimer_new_timer(&timer_config, &gptimer));

    gptimer_alarm_config_t alarm_config = {
        .reload_count = 0,      // When the alarm event occurs, the timer will automatically reload to 0
        .alarm_count = 1000000, // Set the actual alarm period, since the resolution is 1us, 1000000 represents 1s
        .flags.auto_reload_on_alarm = true, // Enable auto-reload function
    };
    // Set the timer's alarm action
    ESP_ERROR_CHECK(gptimer_set_alarm_action(gptimer, &alarm_config));

    gptimer_event_callbacks_t cbs = {
        .on_alarm = example_timer_on_alarm_cb, // Call the user callback function when the alarm event occurs
    };
    // Register timer event callback functions, allowing user context to be carried
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(gptimer, &cbs, NULL));
    // Enable the timer
    ESP_ERROR_CHECK(gptimer_enable(gptimer));
    // Start the timer
    ESP_ERROR_CHECK(gptimer_start(gptimer));

    gpio_reset_pin(MOTOR_IN1_GPIO);
    gpio_set_direction(MOTOR_IN1_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(MOTOR_IN1_GPIO, 1);

    gpio_reset_pin(MOTOR_IN2_GPIO);
    gpio_set_direction(MOTOR_IN2_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(MOTOR_IN2_GPIO, 0);

    gpio_set_direction(TRIG_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(ECHO_PIN, GPIO_MODE_INPUT);

    /*
    if (i2c_master_init() != ESP_OK) {
        fprintf(stderr, "Error al configurar el puerto I2C\n");
        return;
    }

    // Inicializamos con parámetro 1 para usar las direcciones 0x6B y 0x1E
    uint16_t status = lsm9ds1_begin(LSM9DS1_AG_ADDR(1), LSM9DS1_M_ADDR(1), I2C_MASTER_NUM);
    
    if (status == 0) {
        fprintf(stderr, "Error al inicializar los registros del LSM9DS1.\n");
        return;
    }

    printf("¡Sensor LSM9DS1 listo! ID Detectado: 0x%04X\n\n", status);

    // Ajustamos escalas de sensibilidad
    lsm9ds1_setAccelScale(8);     // +/- 8g
    lsm9ds1_setGyroScale(245);    // +/- 245 dps
    lsm9ds1_setMagScale(4);       // +/- 4 Gauss


    while (1) {
        
        int16_t raw_ax = 0, raw_ay = 0, raw_az = 0;
        int16_t raw_gx = 0, raw_gy = 0, raw_gz = 0;
        int16_t raw_mx = 0, raw_my = 0, raw_mz = 0;

        // 1. Leer datos crudos de los 9 ejes
        lsm9ds1_readAccel(&raw_ax, &raw_ay, &raw_az);
        lsm9ds1_readGyro(&raw_gx, &raw_gy, &raw_gz);
        lsm9ds1_readMag(&raw_mx, &raw_my, &raw_mz);

        // 2. Convertir a unidades físicas (gravedad, degrees per second, Gauss)
        float ax = lsm9ds1_calcAccel(raw_ax);
        float ay = lsm9ds1_calcAccel(raw_ay);
        float az = lsm9ds1_calcAccel(raw_az);

        float gx = lsm9ds1_calcGyro(raw_gx);
        float gy = lsm9ds1_calcGyro(raw_gy);
        float gz = lsm9ds1_calcGyro(raw_gz);

        float mx = lsm9ds1_calcMag(raw_mx);
        float my = lsm9ds1_calcMag(raw_my);
        float mz = lsm9ds1_calcMag(raw_mz);

        // 3. Imprimir mediciones
        printf("[ACCEL g]  X: %6.2f | Y: %6.2f | Z: %6.2f\n", ax, ay, az);
        printf("[GYRO dps] X: %6.2f | Y: %6.2f | Z: %6.2f\n", gx, gy, gz);
        printf("[MAG  Ga]  X: %6.2f | Y: %6.2f | Z: %6.2f\n", mx, my, mz);
        printf("---------------------------------------------\n");

        vTaskDelay(pdMS_TO_TICKS(1000));
    } */

    ESP_LOGI(TAG, "Create timer and operator");
    mcpwm_timer_handle_t timer = NULL;
    mcpwm_timer_config_t mcpwm_timer_config = {
        .group_id = 0,
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = SERVO_TIMEBASE_RESOLUTION_HZ,
        .period_ticks = SERVO_TIMEBASE_PERIOD,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
    };
    ESP_ERROR_CHECK(mcpwm_new_timer(&mcpwm_timer_config, &timer));

    mcpwm_oper_handle_t oper = NULL;
    mcpwm_operator_config_t operator_config = {
        .group_id = 0, // operator must be in the same group to the timer
    };
    ESP_ERROR_CHECK(mcpwm_new_operator(&operator_config, &oper));

    ESP_LOGI(TAG, "Connect timer and operator");
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper, timer));

    ESP_LOGI(TAG, "Create comparator and generator from the operator");
    mcpwm_cmpr_handle_t comparator = NULL;
    mcpwm_comparator_config_t comparator_config = {
        .flags.update_cmp_on_tez = true,
    };
    ESP_ERROR_CHECK(mcpwm_new_comparator(oper, &comparator_config, &comparator));

    mcpwm_gen_handle_t generator = NULL;
    mcpwm_generator_config_t generator_config = {
        .gen_gpio_num = SERVO_PULSE_GPIO,
    };
    ESP_ERROR_CHECK(mcpwm_new_generator(oper, &generator_config, &generator));

    // set the initial compare value, so that the servo will spin to the center position
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator, example_angle_to_compare(0)));

    ESP_LOGI(TAG, "Set generator action on timer and compare event");
    // go high on counter empty
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(generator,
                                                              MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    // go low on compare threshold
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(generator,
                                                                MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, comparator, MCPWM_GEN_ACTION_LOW)));

    ESP_LOGI(TAG, "Enable and start timer");
    ESP_ERROR_CHECK(mcpwm_timer_enable(timer));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP));

    int angle = 0;
    int step = 2;
    while (1) {
        ESP_LOGI(TAG, "Angle of rotation: %d", angle);
        ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator, example_angle_to_compare(angle)));
        //Add delay, since it takes time for servo to rotate, usually 200ms/60degree rotation under 5V power supply
        vTaskDelay(pdMS_TO_TICKS(500));
        if ((angle + step) > 60 || (angle + step) < -60) {
            step *= -1;
        }
        angle += step;

        // Codigo nuevo
                // Send trigger pulse
        gpio_set_level(TRIG_PIN, 0);
        esp_rom_delay_us(2);
        gpio_set_level(TRIG_PIN, 1);
        esp_rom_delay_us(10);
        gpio_set_level(TRIG_PIN, 0);

        // Measure echo pulse width
        uint64_t start_time = esp_timer_get_time();
        while (!gpio_get_level(ECHO_PIN)); // Wait for HIGH
        uint64_t echo_start = esp_timer_get_time();
        while (gpio_get_level(ECHO_PIN)); // Wait for LOW
        uint64_t echo_end = esp_timer_get_time();

        uint64_t duration = echo_end - echo_start;
        float distance = (duration * 0.034) / 2;

        printf("Distance: %.2f cm\n", distance);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}