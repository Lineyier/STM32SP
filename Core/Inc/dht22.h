/* dht22.h - DHT22 (AM2302) driver using blocking timing and DWT microsecond delay */
#ifndef __DHT22_H
#define __DHT22_H

#include "stm32f1xx_hal.h"

int dht22_init(void); // enable DWT
int dht22_read(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, float* temperature, float* humidity);

#endif /* __DHT22_H */
