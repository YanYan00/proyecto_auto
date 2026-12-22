#pragma once
#include <stdint.h>

#define I2C_PORT        I2C_NUM_0
#define SDA_PIN         21
#define SCL_PIN         22
#define TCS34725_ADDR   0x29
#define CMD_BIT         0x80
#define CMD_AUTO_INC    0x20

void tcs_init(void);
void task_tcs(void*args);