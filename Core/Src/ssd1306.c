#include "ssd1306.h"
#include <string.h>

extern I2C_HandleTypeDef SSD1306_I2C_PORT;

static uint8_t SSD1306_Buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];
static struct { uint16_t CurrentX; uint16_t CurrentY; uint8_t Initialized; } SSD1306;

void ssd1306_WriteCommand(uint8_t command) {
    HAL_I2C_Mem_Write(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, 0x00, 1, &command, 1, HAL_MAX_DELAY);
}

void ssd1306_WriteData(uint8_t* data, uint16_t size) {
    HAL_I2C_Mem_Write(&SSD1306_I2C_PORT, SSD1306_I2C_ADDR, 0x40, 1, data, size, HAL_MAX_DELAY);
}

void ssd1306_Init(void) {
    HAL_Delay(100);
    ssd1306_WriteCommand(0xAE); // Display off
    ssd1306_WriteCommand(0x20); ssd1306_WriteCommand(0x00); // Horizontal addressing mode
    ssd1306_WriteCommand(0x21); ssd1306_WriteCommand(0x00); ssd1306_WriteCommand(0x7F); // Column address
    ssd1306_WriteCommand(0x22); ssd1306_WriteCommand(0x00); ssd1306_WriteCommand(0x07); // Page address
    ssd1306_WriteCommand(0xA1); // Segment remap
    ssd1306_WriteCommand(0xC8); // COM output scan direction
    ssd1306_WriteCommand(0xA6); // Normal display
    ssd1306_WriteCommand(0xA8); ssd1306_WriteCommand(0x3F); // Multiplex ratio
    ssd1306_WriteCommand(0xD3); ssd1306_WriteCommand(0x00); // Display offset
    ssd1306_WriteCommand(0xD5); ssd1306_WriteCommand(0x80); // Display clock divide
    ssd1306_WriteCommand(0xD9); ssd1306_WriteCommand(0xF1); // Pre-charge period
    ssd1306_WriteCommand(0xDA); ssd1306_WriteCommand(0x12); // COM pins hardware configuration
    ssd1306_WriteCommand(0xDB); ssd1306_WriteCommand(0x40); // VCOMH deselect level
    ssd1306_WriteCommand(0x8D); ssd1306_WriteCommand(0x14); // Charge pump enable
    ssd1306_WriteCommand(0xAF); // Display on
    
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
    SSD1306.CurrentX = 0;
    SSD1306.CurrentY = 0;
    SSD1306.Initialized = 1;
}

void ssd1306_Fill(SSD1306_COLOR color) {
    memset(SSD1306_Buffer, (color == Black) ? 0x00 : 0xFF, sizeof(SSD1306_Buffer));
}

void ssd1306_UpdateScreen(void) {
    for(uint8_t i = 0; i < 8; i++) {
        ssd1306_WriteCommand(0xB0 + i);
        ssd1306_WriteCommand(0x00);
        ssd1306_WriteCommand(0x10);
        ssd1306_WriteData(&SSD1306_Buffer[SSD1306_WIDTH*i], SSD1306_WIDTH);
    }
}

void ssd1306_DrawPixel(uint8_t x, uint8_t y, SSD1306_COLOR color) {
    if(x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
    if(color == White) {
        SSD1306_Buffer[x + (y / 8) * SSD1306_WIDTH] |= 1 << (y % 8);
    } else {
        SSD1306_Buffer[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
    }
}

void ssd1306_SetCursor(uint8_t x, uint8_t y) {
    SSD1306.CurrentX = x;
    SSD1306.CurrentY = y;
}

char ssd1306_WriteChar(char ch, FontDef Font, SSD1306_COLOR color) {
    if (ch < 32 || ch > 126) return 0;
    if (SSD1306_WIDTH < (SSD1306.CurrentX + Font.FontWidth) || 
        SSD1306_HEIGHT < (SSD1306.CurrentY + Font.FontHeight)) return 0;
    
    for(uint32_t i = 0; i < Font.FontHeight; i++) {
        uint16_t b = Font.data[(ch - 32) * Font.FontHeight + i];
        for(uint32_t j = 0; j < Font.FontWidth; j++) {
            if((b << j) & 0x8000) {
                ssd1306_DrawPixel(SSD1306.CurrentX + j, SSD1306.CurrentY + i, color);
            }
        }
    }
    SSD1306.CurrentX += Font.FontWidth;
    return ch;
}

char ssd1306_WriteString(char* str, FontDef Font, SSD1306_COLOR color) {
    while (*str) {
        if (ssd1306_WriteChar(*str, Font, color) != *str) return *str;
        str++;
    }
    return *str;
}

void ssd1306_DrawHLine(uint8_t x, uint8_t y, uint8_t len, SSD1306_COLOR color) {
    for (uint8_t i = 0; i < len; i++) ssd1306_DrawPixel(x + i, y, color);
}

void ssd1306_DrawVLine(uint8_t x, uint8_t y, uint8_t len, SSD1306_COLOR color) {
    for (uint8_t i = 0; i < len; i++) ssd1306_DrawPixel(x, y + i, color);
}

void ssd1306_DrawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    ssd1306_DrawHLine(x1, y1, x2 - x1, color);
    ssd1306_DrawHLine(x1, y2, x2 - x1, color);
    ssd1306_DrawVLine(x1, y1, y2 - y1, color);
    ssd1306_DrawVLine(x2, y1, y2 - y1 + 1, color);
}

void ssd1306_FillRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, SSD1306_COLOR color) {
    for (uint8_t y = y1; y < y2; y++) {
        ssd1306_DrawHLine(x1, y, x2 - x1 + 1, color);
    }
}

void ssd1306_DrawRoundRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t r, SSD1306_COLOR color) {
    ssd1306_DrawHLine(x+r, y, w-2*r, color);
    ssd1306_DrawHLine(x+r, y+h-1, w-2*r, color);
    ssd1306_DrawVLine(x, y+r, h-2*r, color);
    ssd1306_DrawVLine(x+w-1, y+r, h-2*r, color);
    
    // Draw rounded corners (simplified)
    ssd1306_DrawPixel(x+r, y+r, color);
    ssd1306_DrawPixel(x+w-r-1, y+r, color);
    ssd1306_DrawPixel(x+r, y+h-r-1, color);
    ssd1306_DrawPixel(x+w-r-1, y+h-r-1, color);
}

void ssd1306_DrawGauge(uint8_t x, uint8_t y, uint8_t width, uint8_t height, float value, float min, float max) {
    ssd1306_DrawRectangle(x, y, x+width, y+height, White);
    uint8_t fill = (uint8_t)((value - min) / (max - min) * height);
    if(fill > 0) {
        ssd1306_FillRectangle(x+1, y+height-fill, x+width-1, y+height-1, White);
    }
}