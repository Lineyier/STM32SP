/* dht22.c - DHT22 driver */
#include "dht22.h"
#include "stm32f1xx_hal.h"
#include <stdint.h>

static void DWT_Delay_us(volatile uint32_t microseconds) {
    uint32_t clk_cycle_start = DWT->CYCCNT;
    // Convert microseconds to clock cycles
    uint32_t cycles = (SystemCoreClock/1000000L) * microseconds;
    while ((DWT->CYCCNT - clk_cycle_start) < cycles);
}

int dht22_init(void) {
    // DWT already initialized in main project's DWT_Init, but ensure enabled
    if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
    return 0;
}

static void set_pin_output(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

static void set_pin_input(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

int dht22_read(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, float* temperature, float* humidity) {
    uint8_t data[5] = {0,0,0,0,0};
    uint32_t bitidx = 0;
    // Start signal
    set_pin_output(GPIOx, GPIO_Pin);
    HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
    DWT_Delay_us(1100); // >1ms
    HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_SET);
    DWT_Delay_us(30);
    set_pin_input(GPIOx, GPIO_Pin);
    // Wait for response (~80us low, 80us high)
    uint32_t timeout = 0;
    while(HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET) {
        DWT_Delay_us(1);
        if (++timeout > 100) return -1;
    }
    timeout = 0;
    while(HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET) {
        DWT_Delay_us(1);
        if (++timeout > 100) return -2;
    }
    timeout = 0;
    while(HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET) {
        DWT_Delay_us(1);
        if (++timeout > 100) return -3;
    }
    // Read 40 bits
    for (int i = 0; i < 40; i++) {
        // wait for low
        timeout = 0;
        while(HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_RESET) {
            DWT_Delay_us(1);
            if (++timeout > 100) return -4;
        }
        // measure high length
        uint32_t t = 0;
        while(HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) == GPIO_PIN_SET) {
            DWT_Delay_us(1);
            t++;
            if (t > 100) break;
        }
        // if high ~26-28us => 0, >70us =>1 (we used threshold 40)
        uint8_t bit = (t > 40) ? 1 : 0;
        data[i/8] <<= 1;
        data[i/8] |= bit;
    }
    // checksum
    if (data[4] != ((data[0]+data[1]+data[2]+data[3]) & 0xFF)) return -5;
    uint16_t raw_h = (data[0]<<8) | data[1];
    uint16_t raw_t = (data[2]<<8) | data[3];
    *humidity = raw_h / 10.0f;
    if (raw_t & 0x8000) { // negative
        raw_t &= 0x7FFF;
        *temperature = - (raw_t / 10.0f);
    } else {
        *temperature = raw_t / 10.0f;
    }
    return 0;
}
