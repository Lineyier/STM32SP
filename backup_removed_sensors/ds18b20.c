#include "ds18b20.h"

// ??????????? DWT ??? ?????? ????????
#define DWT_CTRL        (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT      (*(volatile uint32_t *)0xE0001004)

extern uint32_t SystemCoreClock;

void delay_us(uint32_t us) {
    uint32_t start_tick = DWT_CYCCNT;
    uint32_t delay_ticks = us * (SystemCoreClock / 1000000);
    while ((DWT_CYCCNT - start_tick) < delay_ticks);
}

static void Set_Pin_Output(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DS18B20_PIN_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DS18B20_PIN_GPIO_Port, &GPIO_InitStruct);
}

static void Set_Pin_Input(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = DS18B20_PIN_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(DS18B20_PIN_GPIO_Port, &GPIO_InitStruct);
}

uint8_t DS18B20_Start(void) {
    uint8_t Response = 0;
    Set_Pin_Output();
    HAL_GPIO_WritePin(DS18B20_PIN_GPIO_Port, DS18B20_PIN_Pin, 0);
    delay_us(480);
    Set_Pin_Input();
    delay_us(80);
    if (!(HAL_GPIO_ReadPin(DS18B20_PIN_GPIO_Port, DS18B20_PIN_Pin))) Response = 1;
    else Response = 0;
    delay_us(400);
    return Response;
}

void DS18B20_Write(uint8_t data) {
    Set_Pin_Output();
    for (int i = 0; i < 8; i++) {
        if ((data & (1 << i)) != 0) { // ?????? '1'
            Set_Pin_Output();
            HAL_GPIO_WritePin(DS18B20_PIN_GPIO_Port, DS18B20_PIN_Pin, 0);
            delay_us(1);
            Set_Pin_Input();
            delay_us(60);
        } else { // ?????? '0'
            Set_Pin_Output();
            HAL_GPIO_WritePin(DS18B20_PIN_GPIO_Port, DS18B20_PIN_Pin, 0);
            delay_us(60);
            Set_Pin_Input();
            delay_us(10); // <<< ??????????: ????????? ????? ?? ?????????????? ?????
        }
    }
}

uint8_t DS18B20_Read(void) {
    uint8_t value = 0;
    Set_Pin_Input();
    for (int i = 0; i < 8; i++) {
        Set_Pin_Output();
        HAL_GPIO_WritePin(DS18B20_PIN_GPIO_Port, DS18B20_PIN_Pin, 0);
        delay_us(2);
        Set_Pin_Input();
        if (HAL_GPIO_ReadPin(DS18B20_PIN_GPIO_Port, DS18B20_PIN_Pin)) {
            value |= 1 << i;
        }
        delay_us(60);
    }
    return value;
}

float DS18B20_Get_Temperature(void) {
    uint8_t temp_byte1, temp_byte2;
    int16_t temp_raw;
    float temperature;

    if (DS18B20_Start() != 1) return -1000.0f;
    DS18B20_Write(0xCC); // ?????????? ROM
    DS18B20_Write(0x44); // ??????? ?? ??????????? ???????????
    HAL_Delay(800);      // ???????? ?????????? ???????????

    if (DS18B20_Start() != 1) return -1000.0f;
    DS18B20_Write(0xCC); // ?????????? ROM
    DS18B20_Write(0xBE); // ??????? ?? ?????? Scratchpad

    temp_byte1 = DS18B20_Read();
    temp_byte2 = DS18B20_Read();
    temp_raw = (temp_byte2 << 8) | temp_byte1;
    temperature = (float)temp_raw / 16.0f;

    return temperature;
}