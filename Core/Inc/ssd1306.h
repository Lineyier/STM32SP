#ifndef __SSD1306_H__
#define __SSD1306_H__

#include "main.h"
#include "ssd1306_fonts.h"

extern I2C_HandleTypeDef hi2c1;
#define SSD1306_I2C_PORT        hi2c1
#define SSD1306_I2C_ADDR        (0x3C << 1)
#define SSD1306_WIDTH           128
#define SSD1306_HEIGHT          64

typedef enum {
    Black = 0x00,
    White = 0x01
} SSD1306_COLOR;

void ssd1306_Init(void);
void ssd1306_Fill(SSD1306_COLOR color);
void ssd1306_UpdateScreen(void);
void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color);
char ssd1306_WriteString(char* str, FontDef Font, SSD1306_COLOR color);
void ssd1306_SetCursor(uint8_t x, uint8_t y);
void ssd1306_DrawVLine(uint8_t x, uint8_t y, uint8_t len, SSD1306_COLOR color);
void ssd1306_DrawHLine(uint8_t x, uint8_t y, uint8_t len, SSD1306_COLOR color);
void ssd1306_DrawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color);
void ssd1306_FillRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color);
void ssd1306_DrawRoundRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t r, SSD1306_COLOR color);
void ssd1306_DrawGauge(uint8_t x, uint8_t y, uint8_t width, uint8_t height, float value, float min, float max);

#endif