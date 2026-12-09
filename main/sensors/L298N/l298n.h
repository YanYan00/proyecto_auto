#pragma once

#include <stdint.h>

#define MOTOR_MIN_PULSEWIDTH_US      10000 // 50% de potencia
#define MOTOR_MAX_PULSEWIDTH_US      19000 // 95% de potencia
#define MOTOR_MIN_DEGREE             -90
#define MOTOR_MAX_DEGREE             90

#define MOTOR_PULSE_GPIO             14    // ENA
#define MOTOR_PULSE_GPIOB            25    // ENB
#define MOTOR_TIMEBASE_RESOLUTION_HZ 1000000
#define MOTOR_TIMEBASE_PERIOD        20000

#define MOTOR_IN1_GPIO               26
#define MOTOR_IN2_GPIO               27
#define MOTOR_IN3_GPIO               32
#define MOTOR_IN4_GPIO               33

void l298n_init(void);
void task_motors(void *args);