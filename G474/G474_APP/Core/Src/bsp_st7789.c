/**
 ******************************************************************************
 * @file    bsp_st7789.c
 * @brief   ST7789 180x90 LCD驱动实现
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 */

#include "bsp_st7789.h"
#include "spi.h"
#include <string.h>
#include <stdlib.h>

/* ======================== ST7789寄存器命令 ======================== */

#define ST7789_NOP       0x00
#define ST7789_SWRESET   0x01
#define ST7789_RDDID     0x04
#define ST7789_RDDST     0x09

#define ST7789_SLPIN     0x10
#define ST7789_SLPOUT    0x11
#define ST7789_PTLON     0x12
#define ST7789_NORON     0x13

#define ST7789_INVOFF    0x20
#define ST7789_INVON     0x21
#define ST7789_DISPOFF   0x28
#define ST7789_DISPON    0x29
#define ST7789_CASET     0x2A
#define ST7789_RASET     0x2B
#define ST7789_RAMWR     0x2C
#define ST7789_RAMRD     0x2E

#define ST7789_PTLAR     0x30
#define ST7789_COLMOD    0x3A
#define ST7789_MADCTL    0x36

/* ======================== 内部变量 ======================== */

static LCD_Direction_t s_lcd_dir = LCD_DIR_0;

/* ======================== 字体数据 ======================== */

// 6x8 ASCII字体 (简化版，仅实现部分常用字符)
static const uint8_t s_font_6x8[][6] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // 空格 (ASCII 32)
    {0x00, 0x00, 0x5F, 0x00, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14, 0x00}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12, 0x00}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62, 0x00}, // %
    {0x36, 0x49, 0x55, 0x22, 0x50, 0x00}, // &
    {0x00, 0x05, 0x03, 0x00, 0x00, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00, 0x00}, // )
    {0x08, 0x2A, 0x1C, 0x2A, 0x08, 0x00}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08, 0x00}, // +
    {0x00, 0x50, 0x30, 0x00, 0x00, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08, 0x00}, // -
    {0x00, 0x60, 0x60, 0x00, 0x00, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02, 0x00}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E, 0x00}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46, 0x00}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31, 0x00}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10, 0x00}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39, 0x00}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30, 0x00}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03, 0x00}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36, 0x00}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E, 0x00}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00, 0x00}, // :
    {0x00, 0x56, 0x36, 0x00, 0x00, 0x00}, // ;
    {0x00, 0x08, 0x14, 0x22, 0x41, 0x00}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14, 0x00}, // =
    {0x41, 0x22, 0x14, 0x08, 0x00, 0x00}, // >
    {0x02, 0x01, 0x51, 0x09, 0x06, 0x00}, // ?
    {0x32, 0x49, 0x79, 0x41, 0x3E, 0x00}, // @
    {0x7E, 0x11, 0x11, 0x11, 0x7E, 0x00}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36, 0x00}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22, 0x00}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C, 0x00}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41, 0x00}, // E
    {0x7F, 0x09, 0x09, 0x01, 0x01, 0x00}, // F
    {0x3E, 0x41, 0x41, 0x51, 0x32, 0x00}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F, 0x00}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01, 0x00}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41, 0x00}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40, 0x00}, // L
    {0x7F, 0x02, 0x04, 0x02, 0x7F, 0x00}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F, 0x00}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E, 0x00}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06, 0x00}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E, 0x00}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46, 0x00}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31, 0x00}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01, 0x00}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F, 0x00}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F, 0x00}, // V
    {0x7F, 0x20, 0x18, 0x20, 0x7F, 0x00}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63, 0x00}, // X
    {0x03, 0x04, 0x78, 0x04, 0x03, 0x00}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43, 0x00}, // Z
};

/* ======================== 底层通信函数 ======================== */

/**
 * @brief 写命令
 */
static void LCD_WriteCmd(uint8_t cmd)
{
    LCD_DC_CMD();
    HAL_SPI_Transmit(&hspi3, &cmd, 1, HAL_MAX_DELAY);
}

/**
 * @brief 写单字节数据
 */
static void LCD_WriteData(uint8_t data)
{
    LCD_DC_DATA();
    HAL_SPI_Transmit(&hspi3, &data, 1, HAL_MAX_DELAY);
}

/**
 * @brief 写多字节数据
 */
static void LCD_WriteDataBuf(uint8_t *buf, uint32_t len)
{
    LCD_DC_DATA();
    HAL_SPI_Transmit(&hspi3, buf, len, HAL_MAX_DELAY);
}

/**
 * @brief 写16位数据
 */
static void LCD_WriteData16(uint16_t data)
{
    uint8_t buf[2] = {data >> 8, data & 0xFF};
    LCD_DC_DATA();
    HAL_SPI_Transmit(&hspi3, buf, 2, HAL_MAX_DELAY);
}

/* ======================== 初始化函数 ======================== */

void BSP_LCD_Reset(void)
{
    LCD_RST_LOW();
    HAL_Delay(10);
    LCD_RST_HIGH();
    HAL_Delay(120);
}

void BSP_LCD_Init(void)
{
    // 硬件复位
    BSP_LCD_Reset();
    
    // 软件复位
    LCD_WriteCmd(ST7789_SWRESET);
    HAL_Delay(120);
    
    // 退出睡眠
    LCD_WriteCmd(ST7789_SLPOUT);
    HAL_Delay(120);
    
    // 颜色模式：RGB565
    LCD_WriteCmd(ST7789_COLMOD);
    LCD_WriteData(0x05);
    
    // 设置显示方向
    BSP_LCD_SetDirection(LCD_DIR_0);
    
    // 关闭反显
    LCD_WriteCmd(ST7789_INVOFF);
    
    // 正常显示模式
    LCD_WriteCmd(ST7789_NORON);
    HAL_Delay(10);
    
    // 打开显示
    LCD_WriteCmd(ST7789_DISPON);
    HAL_Delay(10);
    
    // 清屏
    BSP_LCD_Clear(COLOR_BLACK);
    
    // 打开背光
    BSP_LCD_SetBacklight(1);
}

void BSP_LCD_SetBacklight(uint8_t brightness)
{
    if (brightness) {
        LCD_BLK_ON();
    } else {
        LCD_BLK_OFF();
    }
}

void BSP_LCD_SetDirection(LCD_Direction_t dir)
{
    s_lcd_dir = dir;
    
    LCD_WriteCmd(ST7789_MADCTL);
    
    switch (dir) {
        case LCD_DIR_0:
            LCD_WriteData(0x00);
            break;
        case LCD_DIR_90:
            LCD_WriteData(0x60);
            break;
        case LCD_DIR_180:
            LCD_WriteData(0xC0);
            break;
        case LCD_DIR_270:
            LCD_WriteData(0xA0);
            break;
    }
}

void BSP_LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    // 列地址设置
    LCD_WriteCmd(ST7789_CASET);
    LCD_WriteData16(x0 + 52);  // ST7789 180x90显示偏移
    LCD_WriteData16(x1 + 52);
    
    // 行地址设置
    LCD_WriteCmd(ST7789_RASET);
    LCD_WriteData16(y0 + 40);  // ST7789 180x90显示偏移
    LCD_WriteData16(y1 + 40);
    
    // 写入RAM
    LCD_WriteCmd(ST7789_RAMWR);
}

void BSP_LCD_Clear(uint16_t color)
{
    uint16_t i, j;
    uint8_t buf[LCD_WIDTH * 2];
    
    // 填充一行数据
    for (i = 0; i < LCD_WIDTH; i++) {
        buf[i * 2] = color >> 8;
        buf[i * 2 + 1] = color & 0xFF;
    }
    
    BSP_LCD_SetWindow(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
    
    // 逐行填充
    for (j = 0; j < LCD_HEIGHT; j++) {
        LCD_WriteDataBuf(buf, LCD_WIDTH * 2);
    }
}

/* ======================== 图形绘制 ======================== */

void BSP_LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    
    BSP_LCD_SetWindow(x, y, x, y);
    LCD_WriteData16(color);
}

void BSP_LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int16_t dx = abs(x1 - x0);
    int16_t dy = abs(y1 - y0);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx - dy;
    int16_t e2;
    
    while (1) {
        BSP_LCD_DrawPixel(x0, y0, color);
        
        if (x0 == x1 && y0 == y1) break;
        
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void BSP_LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    BSP_LCD_DrawLine(x0, y0, x1, y0, color);  // 上
    BSP_LCD_DrawLine(x0, y1, x1, y1, color);  // 下
    BSP_LCD_DrawLine(x0, y0, x0, y1, color);  // 左
    BSP_LCD_DrawLine(x1, y0, x1, y1, color);  // 右
}

void BSP_LCD_FillRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    uint16_t i, j;
    uint16_t width = x1 - x0 + 1;
    uint16_t height = y1 - y0 + 1;
    
    if (x0 >= LCD_WIDTH || y0 >= LCD_HEIGHT) return;
    if (x1 >= LCD_WIDTH) x1 = LCD_WIDTH - 1;
    if (y1 >= LCD_HEIGHT) y1 = LCD_HEIGHT - 1;
    
    uint8_t *buf = (uint8_t *)malloc(width * 2);
    if (buf == NULL) return;
    
    // 填充一行数据
    for (i = 0; i < width; i++) {
        buf[i * 2] = color >> 8;
        buf[i * 2 + 1] = color & 0xFF;
    }
    
    BSP_LCD_SetWindow(x0, y0, x1, y1);
    
    // 逐行填充
    for (j = 0; j < height; j++) {
        LCD_WriteDataBuf(buf, width * 2);
    }
    
    free(buf);
}

void BSP_LCD_DrawCircle(uint16_t x, uint16_t y, uint16_t r, uint16_t color)
{
    int16_t a = 0, b = r;
    int16_t d = 3 - (r << 1);
    
    while (a <= b) {
        BSP_LCD_DrawPixel(x - b, y - a, color);
        BSP_LCD_DrawPixel(x + b, y - a, color);
        BSP_LCD_DrawPixel(x - a, y + b, color);
        BSP_LCD_DrawPixel(x - a, y - b, color);
        BSP_LCD_DrawPixel(x + b, y + a, color);
        BSP_LCD_DrawPixel(x + a, y - b, color);
        BSP_LCD_DrawPixel(x + a, y + b, color);
        BSP_LCD_DrawPixel(x - b, y + a, color);
        a++;
        
        if (d < 0) {
            d += 4 * a + 6;
        } else {
            d += 10 + 4 * (a - b);
            b--;
        }
    }
}

/* ======================== 文字显示 ======================== */

void BSP_LCD_ShowChar(uint16_t x, uint16_t y, char ch, LCD_Font_t font,
                      uint16_t color, uint16_t bg_color)
{
    uint8_t i, j;
    uint8_t temp;
    
    if (ch < 32 || ch > 90) ch = 32;  // 超出范围显示空格
    
    const uint8_t *pFont = s_font_6x8[ch - 32];
    
    for (i = 0; i < 6; i++) {
        temp = pFont[i];
        for (j = 0; j < 8; j++) {
            if (temp & 0x01) {
                BSP_LCD_DrawPixel(x + i, y + j, color);
            } else {
                BSP_LCD_DrawPixel(x + i, y + j, bg_color);
            }
            temp >>= 1;
        }
    }
}

void BSP_LCD_ShowString(uint16_t x, uint16_t y, const char *str, LCD_Font_t font,
                        uint16_t color, uint16_t bg_color)
{
    uint16_t x0 = x;
    
    while (*str) {
        if (*str == '\n') {
            y += 10;  // 换行
            x = x0;
        } else {
            BSP_LCD_ShowChar(x, y, *str, font, color, bg_color);
            x += 6;
        }
        str++;
    }
}

void BSP_LCD_ShowNum(uint16_t x, uint16_t y, int32_t num, uint8_t len,
                     LCD_Font_t font, uint16_t color, uint16_t bg_color)
{
    char buf[12];
    uint8_t i = 0;
    bool negative = (num < 0);
    
    if (negative) num = -num;
    
    // 转换为字符串
    do {
        buf[i++] = (num % 10) + '0';
        num /= 10;
    } while (num && i < 11);
    
    if (negative) buf[i++] = '-';
    
    // 补齐位数
    while (i < len && i < 11) {
        buf[i++] = ' ';
    }
    
    buf[i] = '\0';
    
    // 反转字符串
    for (uint8_t j = 0; j < i / 2; j++) {
        char temp = buf[j];
        buf[j] = buf[i - 1 - j];
        buf[i - 1 - j] = temp;
    }
    
    BSP_LCD_ShowString(x, y, buf, font, color, bg_color);
}

void BSP_LCD_ShowFloat(uint16_t x, uint16_t y, float num, uint8_t int_len,
                       uint8_t frac_len, LCD_Font_t font, uint16_t color, uint16_t bg_color)
{
    int32_t int_part = (int32_t)num;
    int32_t frac_part = (int32_t)((num - int_part) * 1000);
    if (frac_part < 0) frac_part = -frac_part;
    
    BSP_LCD_ShowNum(x, y, int_part, int_len, font, color, bg_color);
    BSP_LCD_ShowChar(x + int_len * 6, y, '.', font, color, bg_color);
    BSP_LCD_ShowNum(x + (int_len + 1) * 6, y, frac_part, frac_len, font, color, bg_color);
}

/* ======================== 波形显示 ======================== */

void BSP_LCD_WaveformInit(LCD_Waveform_t *wf, int16_t min_val, int16_t max_val,
                          uint16_t color, uint16_t bg_color)
{
    wf->min_val = min_val;
    wf->max_val = max_val;
    wf->color = color;
    wf->bg_color = bg_color;
    wf->write_index = 0;
    memset(wf->data, 0, sizeof(wf->data));
}

void BSP_LCD_WaveformAddPoint(LCD_Waveform_t *wf, int16_t value)
{
    wf->data[wf->write_index] = value;
    wf->write_index = (wf->write_index + 1) % LCD_WIDTH;
}

void BSP_LCD_DrawWaveform(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          LCD_Waveform_t *wf)
{
    uint16_t i;
    int16_t y_pos, y_prev;
    int16_t range = wf->max_val - wf->min_val;
    
    if (range == 0) range = 1;
    
    // 绘制背景
    BSP_LCD_FillRect(x, y, x + width - 1, y + height - 1, wf->bg_color);
    
    // 绘制中线
    BSP_LCD_DrawLine(x, y + height / 2, x + width - 1, y + height / 2, COLOR_DGRAY);
    
    // 绘制波形
    y_prev = y + height - (int32_t)(wf->data[0] - wf->min_val) * height / range;
    
    for (i = 1; i < width; i++) {
        y_pos = y + height - (int32_t)(wf->data[i] - wf->min_val) * height / range;
        BSP_LCD_DrawLine(x + i - 1, y_prev, x + i, y_pos, wf->color);
        y_prev = y_pos;
    }
}

/* ======================== UI辅助函数 ======================== */

void BSP_LCD_DrawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                             uint8_t percent, uint16_t color, uint16_t bg_color)
{
    if (percent > 100) percent = 100;
    
    uint16_t filled_width = (uint32_t)width * percent / 100;
    
    // 绘制外框
    BSP_LCD_DrawRect(x, y, x + width - 1, y + height - 1, COLOR_WHITE);
    
    // 填充背景
    if (filled_width < width - 2) {
        BSP_LCD_FillRect(x + filled_width + 1, y + 1, x + width - 2, y + height - 2, bg_color);
    }
    
    // 填充进度
    if (filled_width > 2) {
        BSP_LCD_FillRect(x + 1, y + 1, x + filled_width, y + height - 2, color);
    }
}
