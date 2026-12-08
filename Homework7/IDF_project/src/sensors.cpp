#include "sensors.hpp"
#include "config.hpp"
#include <cmath>
#include <cstdint>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

static const char *TAG = "SENSORS";

constexpr uint8_t MPU_ADDR     = 0x68;
constexpr uint8_t WHO_AM_I     = 0x75;
constexpr uint8_t PWR_MGMT_1   = 0x6B;
constexpr uint8_t ACCEL_CONFIG = 0x1C;
constexpr uint8_t GYRO_CONFIG  = 0x1B;
constexpr uint8_t ACCEL_XOUT_H = 0x3B;

i2c_master_bus_handle_t i2cBus = nullptr;
i2c_master_dev_handle_t mpu    = nullptr;
adc_oneshot_unit_handle_t adc  = nullptr;
bool mpuReady = false;

esp_err_t writeReg(uint8_t reg, uint8_t val) {
    uint8_t data[2] = {reg, val};
    return i2c_master_transmit(mpu, data, sizeof(data), 50);
}

esp_err_t readRegs(uint8_t reg, uint8_t *data, size_t len) {
    return i2c_master_transmit_receive(mpu, &reg, 1, data, len, 50);
}

int16_t combineBytes(uint8_t hi, uint8_t lo) {
    return static_cast<int16_t>((static_cast<uint16_t>(hi) << 8) | lo);
}

bool isIrTriggered(gpio_num_t pin) {
    int lvl = gpio_get_level(pin);
    return IR_ACTIVE_LOW ? (lvl == 0) : (lvl == 1);
}

bool initMPU6050() {
    i2c_master_bus_config_t busCfg = {};
    busCfg.i2c_port = I2C_NUM_0;
    busCfg.sda_io_num = SDA_PIN;
    busCfg.scl_io_num = SCL_PIN;
    busCfg.clk_source = I2C_CLK_SRC_DEFAULT;
    busCfg.glitch_ignore_cnt = 7;
    busCfg.flags.enable_internal_pullup = true;
    if (i2c_new_master_bus(&busCfg, &i2cBus) != ESP_OK) return false;

    i2c_device_config_t devCfg = {};
    devCfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    devCfg.device_address  = MPU_ADDR;
    devCfg.scl_speed_hz    = 100000;
    if (i2c_master_bus_add_device(i2cBus, &devCfg, &mpu) != ESP_OK) return false;

    uint8_t who = 0;
    if (readRegs(WHO_AM_I, &who, 1) != ESP_OK || who != 0x68) {
        ESP_LOGW(TAG, "MPU6050 not detected");
        return false;
    }
    if (writeReg(PWR_MGMT_1, 0x00) != ESP_OK) return false;
    vTaskDelay(pdMS_TO_TICKS(50));
    writeReg(ACCEL_CONFIG, 0x00);
    writeReg(GYRO_CONFIG, 0x00);
    ESP_LOGI(TAG, "MPU6050 ready");
    return true;
}

} // namespace

void sensorsInit() {
    // IR sensors
    gpio_config_t irCfg = {};
    irCfg.pin_bit_mask = (1ULL << IR_LEFT_PIN) | (1ULL << IR_RIGHT_PIN);
    irCfg.mode = GPIO_MODE_INPUT;
    ESP_ERROR_CHECK(gpio_config(&irCfg));

    // LDR
    adc_oneshot_unit_init_cfg_t unitCfg = {};
    unitCfg.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unitCfg, &adc));

    adc_oneshot_chan_cfg_t chCfg = {};
    chCfg.bitwidth = ADC_BITWIDTH_12;
    chCfg.atten    = ADC_ATTEN_DB_12;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, LDR_CHANNEL, &chCfg));

    // MPU6050
    mpuReady = initMPU6050();
}

bool sensorsIsLeftIrTriggered()  { return isIrTriggered(IR_LEFT_PIN); }
bool sensorsIsRightIrTriggered() { return isIrTriggered(IR_RIGHT_PIN); }

int sensorsReadLdr() {
    int raw = 0;
    adc_oneshot_read(adc, LDR_CHANNEL, &raw);
    return raw;
}

bool sensorsDetectShake() {
    if (!mpuReady) return false;
    uint8_t d[6];
    if (readRegs(ACCEL_XOUT_H, d, 6) != ESP_OK) return false;
    float ax = combineBytes(d[0], d[1]) / 16384.0f;
    float ay = combineBytes(d[2], d[3]) / 16384.0f;
    float az = combineBytes(d[4], d[5]) / 16384.0f;
    float mag = sqrtf(ax * ax + ay * ay + az * az);
    return fabsf(mag - 1.0f) > SHAKE_THRESHOLD_G;
}