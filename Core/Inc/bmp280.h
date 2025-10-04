/* bmp280.h - minimal BMP280 driver for STM32 HAL (I2C) */
#ifndef __BMP280_H
#define __BMP280_H

#include "stm32f1xx_hal.h"

int bmp280_init(I2C_HandleTypeDef *hi2c);
int bmp280_read(float *temperature, float *pressure);

#endif /* __BMP280_H */
