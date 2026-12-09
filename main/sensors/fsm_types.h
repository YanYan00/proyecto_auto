#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// Events sent by sensors to the queue
typedef enum {
    EV_RED_LIGHT,
    EV_GREEN_LIGHT,
    EV_OBSTACLE_DETECTED,
    EV_PATH_CLEAR,
    EV_END_CYCLE
} eEvent;

// States the car can be in
typedef enum {
    STATE_FOLLOWING_LINE,
    STATE_STOPPED_AT_LIGHT,
    STATE_AVOIDING_OBSTACLE,
    STATE_CYCLE_COMPLETED
} eState;

// Global queue shared across tasks (defined in main.c)
extern QueueHandle_t queue_events;