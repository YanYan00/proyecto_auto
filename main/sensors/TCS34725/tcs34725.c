#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"


static const char *TAG = "TCS34725";

static esp_err_t tcs_write_reg(uint8_t reg, uint8_t val) {
    uint8_t buf[2] = { (uint8_t)(CMD_BIT | reg), val };
    return i2c_master_write_to_device(I2C_PORT, TCS34725_ADDR, buf, sizeof(buf), pdMS_TO_TICKS(100));
}

static esp_err_t tcs_read_regs(uint8_t reg, uint8_t *data, size_t len) {
    uint8_t cmd = CMD_BIT | CMD_AUTO_INC | reg;
    return i2c_master_write_read_device(I2C_PORT, TCS34725_ADDR, &cmd, 1, data, len, pdMS_TO_TICKS(100));
}
void tcs_init(void){
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 400000,
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_PORT, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT, conf.mode, 0, 0, 0));    
}
void task_tcs(void *args) {
    uint8_t id = 0;
    if (tcs_read_regs(0x12, &id, 1) != ESP_OK || (id != 0x44 && id != 0x4D)) {
        ESP_LOGE(TAG, "Sensor no encontrado (ID=0x%02X)", id);
        return;
    }

    tcs_write_reg(0x01, 0xD5); // ATIME ~101 ms
    tcs_write_reg(0x00, 0x01); // PON
    vTaskDelay(pdMS_TO_TICKS(5));
    tcs_write_reg(0x00, 0x03); // PON + AEN

    while (1) {
        uint8_t raw[8] = {0};
        if (tcs_read_regs(0x14, raw, sizeof(raw)) == ESP_OK) {
            uint16_t c = (uint16_t)(raw[1] << 8) | raw[0];
            uint16_t r = (uint16_t)(raw[3] << 8) | raw[2];
            uint16_t g = (uint16_t)(raw[5] << 8) | raw[4];
            uint16_t b = (uint16_t)(raw[7] << 8) | raw[6];
            ESP_LOGI(TAG, "R=%u G=%u B=%u C=%u", r, g, b, c);
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}