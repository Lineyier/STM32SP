/* bmp280.c - minimal BMP280 driver (I2C) */
#include "bmp280.h"
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdint.h>

static I2C_HandleTypeDef *bmp_i2c;
static uint16_t bmp_i2c_addr = 0; /* actual I2C address (7-bit <<1) */
static uint16_t dig_T1;
static int16_t dig_T2;
static int16_t dig_T3;
static uint16_t dig_P1;
static int16_t dig_P2;
static int16_t dig_P3;
static int16_t dig_P4;
static int16_t dig_P5;
static int16_t dig_P6;
static int16_t dig_P7;
static int16_t dig_P8;
static int16_t dig_P9;
static int32_t t_fine;

static int bmp280_read_regs(uint8_t reg, uint8_t *buf, uint8_t len) {
    if (bmp_i2c == NULL) return -1;
    if (bmp_i2c_addr != 0) {
        if (HAL_I2C_Mem_Read(bmp_i2c, bmp_i2c_addr, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 200) == HAL_OK) return 0;
        return -1;
    }
    /* if address not set yet, try common addresses 0x76 and 0x77 */
    if (HAL_I2C_Mem_Read(bmp_i2c, (0x76<<1), reg, I2C_MEMADD_SIZE_8BIT, buf, len, 200) == HAL_OK) { bmp_i2c_addr = (0x76<<1); return 0; }
    if (HAL_I2C_Mem_Read(bmp_i2c, (0x77<<1), reg, I2C_MEMADD_SIZE_8BIT, buf, len, 200) == HAL_OK) { bmp_i2c_addr = (0x77<<1); return 0; }
    return -1;
}

int bmp280_init(I2C_HandleTypeDef *hi2c) {
    bmp_i2c = hi2c;
    uint8_t id = 0;
    if (bmp280_read_regs(0xD0, &id, 1) != 0) return -1;
    if (id != 0x58 && id != 0x60) { // 0x58 for BMP280, 0x60 for BME280
        return -2;
    }
    // read calibration
    uint8_t calib[24];
    if (bmp280_read_regs(0x88, calib, 24) != 0) return -3;
    dig_T1 = (uint16_t)(calib[1] << 8 | calib[0]);
    dig_T2 = (int16_t)(calib[3] << 8 | calib[2]);
    dig_T3 = (int16_t)(calib[5] << 8 | calib[4]);
    dig_P1 = (uint16_t)(calib[7] << 8 | calib[6]);
    dig_P2 = (int16_t)(calib[9] << 8 | calib[8]);
    dig_P3 = (int16_t)(calib[11] << 8 | calib[10]);
    dig_P4 = (int16_t)(calib[13] << 8 | calib[12]);
    dig_P5 = (int16_t)(calib[15] << 8 | calib[14]);
    dig_P6 = (int16_t)(calib[17] << 8 | calib[16]);
    dig_P7 = (int16_t)(calib[19] << 8 | calib[18]);
    dig_P8 = (int16_t)(calib[21] << 8 | calib[20]);
    dig_P9 = (int16_t)(calib[23] << 8 | calib[22]);
    // set ctrl_meas: temp and pressure oversampling x1, normal mode
    uint8_t ctrl_meas = (1<<5) | (1<<2) | (3); // osrs_t=1, osrs_p=1, mode=3(normal)
    if (HAL_I2C_Mem_Write(bmp_i2c, bmp_i2c_addr, 0xF4, I2C_MEMADD_SIZE_8BIT, &ctrl_meas, 1, 200) != HAL_OK) return -4;
    // config: standby 250ms, filter off
    uint8_t config = (5<<5);
    if (HAL_I2C_Mem_Write(bmp_i2c, bmp_i2c_addr, 0xF5, I2C_MEMADD_SIZE_8BIT, &config, 1, 200) != HAL_OK) return -5;
    return 0;
}

static int bmp280_compensate_T(int32_t adc_T, float *out_T) {
    int32_t var1, var2;
    var1 = ((((adc_T>>3) - ((int32_t)dig_T1<<1))) * ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T>>4) - ((int32_t)dig_T1)) * ((adc_T>>4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
    t_fine = var1 + var2;
    *out_T = (t_fine * 5 + 128) >> 8;
    *out_T = *out_T / 100.0f;
    return 0;
}

static int bmp280_compensate_P(int32_t adc_P, float *out_P) {
    int64_t var1, var2, p;
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)dig_P6;
    var2 = var2 + ((var1*(int64_t)dig_P5)<<17);
    var2 = var2 + (((int64_t)dig_P4)<<35);
    var1 = ((var1 * var1 * (int64_t)dig_P3)>>8) + ((var1 * (int64_t)dig_P2)<<12);
    var1 = (((((int64_t)1)<<47)+var1))*((int64_t)dig_P1)>>33;
    if (var1 == 0) { *out_P = 0; return -1; }
    p = 1048576 - adc_P;
    p = (((p<<31) - var2) * 3125) / var1;
    var1 = (((int64_t)dig_P9) * (p>>13) * (p>>13)) >> 25;
    var2 = (((int64_t)dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)dig_P7)<<4);
    *out_P = (float)p / 256.0f;
    return 0;
}

int bmp280_read(float *temperature, float *pressure) {
    uint8_t data[6];
    if (bmp280_read_regs(0xF7, data, 6) != 0) return -1;
    int32_t adc_P = (int32_t)((((uint32_t)data[0])<<12) | (((uint32_t)data[1])<<4) | ((data[2])>>4));
    int32_t adc_T = (int32_t)((((uint32_t)data[3])<<12) | (((uint32_t)data[4])<<4) | ((data[5])>>4));
    float T=0; 
    if (bmp280_compensate_T(adc_T, &T) != 0) return -2;
    if (bmp280_compensate_P(adc_P, pressure) != 0) return -3;
    *temperature = T;
    *pressure = *pressure / 100.0f; // Pa -> hPa
    return 0;
}
