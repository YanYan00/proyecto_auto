#include "l298n.h"
#include "fsm_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/mcpwm_prelude.h"
#include "esp_log.h"

static const char *TAG = "L298N";

// Handles globales privados para poder cambiar la velocidad desde task_motors
static mcpwm_cmpr_handle_t comparator = NULL;
static mcpwm_cmpr_handle_t comparator_b = NULL;

static inline uint32_t example_angle_to_compare(int angle) {
    return (angle - MOTOR_MIN_DEGREE) * (MOTOR_MAX_PULSEWIDTH_US - MOTOR_MIN_PULSEWIDTH_US) / (MOTOR_MAX_DEGREE - MOTOR_MIN_DEGREE) + MOTOR_MIN_PULSEWIDTH_US;
}

void l298n_init(void) {
    gpio_reset_pin(MOTOR_IN1_GPIO);
    gpio_set_direction(MOTOR_IN1_GPIO, GPIO_MODE_OUTPUT);

    gpio_reset_pin(MOTOR_IN2_GPIO);
    gpio_set_direction(MOTOR_IN2_GPIO, GPIO_MODE_OUTPUT);
    
    gpio_reset_pin(MOTOR_IN3_GPIO);
    gpio_set_direction(MOTOR_IN3_GPIO, GPIO_MODE_OUTPUT);

    gpio_reset_pin(MOTOR_IN4_GPIO);
    gpio_set_direction(MOTOR_IN4_GPIO, GPIO_MODE_OUTPUT);

    ESP_LOGI(TAG, "Create timer and operator");
    mcpwm_timer_handle_t timer = NULL;
    mcpwm_timer_config_t mcpwm_timer_config = {
        .group_id = 0,
        .clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT,
        .resolution_hz = MOTOR_TIMEBASE_RESOLUTION_HZ,
        .period_ticks = MOTOR_TIMEBASE_PERIOD,
        .count_mode = MCPWM_TIMER_COUNT_MODE_UP,
    };
    ESP_ERROR_CHECK(mcpwm_new_timer(&mcpwm_timer_config, &timer));

    mcpwm_oper_handle_t oper = NULL;
    mcpwm_operator_config_t operator_config = {
        .group_id = 0,
    };
    ESP_ERROR_CHECK(mcpwm_new_operator(&operator_config, &oper));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper, timer));

    mcpwm_comparator_config_t comparator_config = {
        .flags.update_cmp_on_tez = true,
    };
    ESP_ERROR_CHECK(mcpwm_new_comparator(oper, &comparator_config, &comparator));
    ESP_ERROR_CHECK(mcpwm_new_comparator(oper, &comparator_config, &comparator_b));

    mcpwm_gen_handle_t generator = NULL;
    mcpwm_generator_config_t generator_config = {
        .gen_gpio_num = MOTOR_PULSE_GPIO,
    };
    ESP_ERROR_CHECK(mcpwm_new_generator(oper, &generator_config, &generator));

    mcpwm_gen_handle_t generator_b = NULL;
    mcpwm_generator_config_t generator_b_config = {
        .gen_gpio_num = MOTOR_PULSE_GPIOB,
    };
    ESP_ERROR_CHECK(mcpwm_new_generator(oper, &generator_b_config, &generator_b));

    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(generator,
        MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(generator,
        MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, comparator, MCPWM_GEN_ACTION_LOW)));

    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(generator_b,
        MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(generator_b,
        MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, comparator_b, MCPWM_GEN_ACTION_LOW)));

    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator, 0));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_b, 0));

    ESP_ERROR_CHECK(mcpwm_timer_enable(timer));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer, MCPWM_TIMER_START_NO_STOP));
}

void task_motors(void *args) {
    eState actual_state = STATE_FOLLOWING_LINE;
    eEvent ev;
    int angle = 0;
    int step = 2;
    int contador_ms = 0;

    while (1) {
        if (xQueueReceive(queue_events, &ev, 0) == pdTRUE) {
            if (ev == EV_RED_LIGHT && actual_state != STATE_STOPPED_AT_LIGHT) {
                actual_state = STATE_STOPPED_AT_LIGHT;
                ESP_LOGW(TAG, "Semaforo en rojo -> Deteniendo");
            }
            else if (ev == EV_GREEN_LIGHT && actual_state == STATE_STOPPED_AT_LIGHT) {
                actual_state = STATE_FOLLOWING_LINE;
                ESP_LOGI(TAG, "Semaforo en verde -> Avanzando");
            }
            else if (actual_state != STATE_STOPPED_AT_LIGHT) {
                if (ev == EV_OBSTACLE_DETECTED && actual_state != STATE_AVOIDING_OBSTACLE) {
                    actual_state = STATE_AVOIDING_OBSTACLE;
                    ESP_LOGW(TAG, "Obstaculo a <= 20 cm -> Frenando motores");
                } 
                else if (ev == EV_PATH_CLEAR && actual_state != STATE_FOLLOWING_LINE) {
                    actual_state = STATE_FOLLOWING_LINE;
                    ESP_LOGI(TAG, "Camino despejado -> Avanzando");}}}
        switch (actual_state) {
            case STATE_FOLLOWING_LINE:
                gpio_set_level(MOTOR_IN1_GPIO, 0);
                gpio_set_level(MOTOR_IN2_GPIO, 1);
                gpio_set_level(MOTOR_IN3_GPIO, 0);  
                gpio_set_level(MOTOR_IN4_GPIO, 1);
                if (contador_ms >= 500) {
                    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator, example_angle_to_compare(angle)));
                    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_b, example_angle_to_compare(angle)));

                    if ((angle + step) > 60 || (angle + step) < -60) {
                        step *= -1;
                    }
                    angle += step;
                    contador_ms = 0;
                }
                contador_ms += 20;
                break;
            case STATE_STOPPED_AT_LIGHT:
                ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator, 0));
                ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_b, 0));
                gpio_set_level(MOTOR_IN1_GPIO, 0);
                gpio_set_level(MOTOR_IN2_GPIO, 0);
                gpio_set_level(MOTOR_IN3_GPIO, 0);
                gpio_set_level(MOTOR_IN4_GPIO, 0);
                break;

            case STATE_AVOIDING_OBSTACLE:
                ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator, 0));
                ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_b, 0));
                gpio_set_level(MOTOR_IN1_GPIO, 0);
                gpio_set_level(MOTOR_IN2_GPIO, 0);
                gpio_set_level(MOTOR_IN3_GPIO, 0);
                gpio_set_level(MOTOR_IN4_GPIO, 0);
                //Codigo de recalculamiento de ruta
                break;

            case STATE_CYCLE_COMPLETED:
                break;

            default:
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}