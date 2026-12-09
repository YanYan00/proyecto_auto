#include <stdio.h>
#include <stdlib.h>
#include "fsm_types.h"
#include "HC-SR04/hcsr04.h"
#include "L298N/l298n.h"
#include "freertos/task.h"

QueueHandle_t queue_events;

void app_main(void) 
{
    hcsr04_init();
    l298n_init();

    queue_events = xQueueCreate(10,sizeof(eEvent));

    xTaskCreate(task_sensors, "Sensores", 4096, NULL, 2 , NULL);
    xTaskCreate(task_motors, "Motores", 4096, NULL, 3, NULL);

}