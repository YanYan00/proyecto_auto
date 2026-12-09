#pragma once

#define TRIG_PIN              17
#define ECHO_PIN              21
#define ULTRASONIC_TIMEOUT_US 30000

void hcsr04_init(void);
float read_ultrasonic_cm(void);
void task_sensors(void *args);