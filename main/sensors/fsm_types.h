#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

// Events sent by sensors to the queue
typedef enum {
    EV_RED_LIGHT,
    EV_YELLOW_LIGHT,
    EV_GREEN_LIGHT,
    EV_OBSTACLE_DETECTED,
    EV_PATH_CLEAR,
    EV_ROUTE_FOUND,
    EV_END_CYCLE
} eEvent;

// States in car
typedef enum {
    STATE_FOLLOWING_LINE,
    STATE_DECREASE_POWER,
    STATE_STOPPED_AT_LIGHT,
    STATE_AVOIDING_OBSTACLE,
    STATE_RECALCULATE_ROUTE,
    STATE_CYCLE_COMPLETED
} eState;

// Global queue
extern QueueHandle_t queue_events;