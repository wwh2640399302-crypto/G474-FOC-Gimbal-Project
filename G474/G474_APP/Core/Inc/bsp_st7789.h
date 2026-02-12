/**
 ******************************************************************************
 * @file    bsp_st7789.h
 * @brief   ST7789 180x90 LCD驱动头文件
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 * 
 * 硬件配置:
 *   - SPI3: 数据通信 (MOSI, SCK)
 *   - DC:   数据/命令选择
 *   - RST:  复位引脚
 *   - CS:   片选 (SPI3_NSS)
 *   - BLK:  背光控制
 * 
 * 功能特性:
 *   - 180x90 RGB565彩色显示
 *   - 硬件SPI加速
 *   - 基础图形绘制 (点、线、矩形、圆)
 *   - 字符显示 (ASCII 6x8字体)
 *   - 实时波形绘制
 *   - 双缓冲支持（可选）
 * 
 ******************************************************************************
 */

#ifndef __BSP_ST7789_H
#define __BSP_ST7789_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"
#include "main.h"  // 获取CubeMX定义的引脚宏
#include <stdint.h>
#include <stdbool.h>

/* ======================== 硬件配置 ======================== */

// SPI句柄（需在spi.c中初始化）
extern SPI_HandleTypeDef hspi3;

// GPIO引脚定义（从CubeMX main.h中获取）
#define LCD_DC_PIN       LCD_DC_Pin        // PD2 数据/命令选择引脚
#define LCD_DC_PORT      LCD_DC_GPIO_Port
#define LCD_RST_PIN      LCD_RESET_Pin     // PC11 复位引脚
#define LCD_RST_PORT     LCD_RESET_GPIO_Port
#define LCD_BLK_PIN      LCD_BLK_Pin       // PB3 背光控制
#define LCD_BLK_PORT     LCD_BLK_GPIO_Port

// 引脚操作宏
#define LCD_DC_DATA()    HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET)
#define LCD_DC_CMD()     HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_RESET)
#define LCD_RST_HIGH()   HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_SET)
#define LCD_RST_LOW()    HAL_GPIO_WritePin(LCD_RST_PORT, LCD_RST_PIN, GPIO_PIN_RESET)
#define LCD_BLK_ON()     HAL_GPIO_WritePin(LCD_BLK_PORT, LCD_BLK_PIN, GPIO_PIN_SET)
#define LCD_BLK_OFF()    HAL_GPIO_WritePin(LCD_BLK_PORT, LCD_BLK_PIN, GPIO_PIN_RESET)

/* ======================== 显示参数 ======================== */

#define LCD_WIDTH        180    // 显示宽度
#define LCD_HEIGHT       90     // 显示高度
#define LCD_TOTAL_PIXELS (LCD_WIDTH * LCD_HEIGHT)

/* ======================== 颜色定义 (RGB565) ======================== */

#define COLOR_BLACK      0x0000
#define COLOR_NAVY       0x000F
#define COLOR_DGREEN     0x03E0
#define COLOR_DCYAN      0x03EF
#define COLOR_MAROON     0x7800
#define COLOR_PURPLE     0x780F
#define COLOR_OLIVE      0x7BE0
#define COLOR_LGRAY      0xC618
#define COLOR_DGRAY      0x7BEF
#define COLOR_BLUE       0x001F
#define COLOR_GREEN      0x07E0
#define COLOR_CYAN       0x07FF
#define COLOR_RED        0xF800
#define COLOR_MAGENTA    0xF81F
#define COLOR_YELLOW     0xFFE0
#define COLOR_WHITE      0xFFFF

/* ======================== 数据结构 ======================== */

/**
 * @brief 显示方向枚举
 */
typedef enum {
    LCD_DIR_0   = 0,    // 正常方向
    LCD_DIR_90  = 1,    // 旋转90度
    LCD_DIR_180 = 2,    // 旋转180度
    LCD_DIR_270 = 3     // 旋转270度
} LCD_Direction_t;

/**
 * @brief 字体大小枚举
 */
typedef enum {
    FONT_6X8   = 0,     // 6x8 ASCII字体
    FONT_8X16  = 1,     // 8x16 ASCII字体
} LCD_Font_t;

/**
 * @brief 波形缓冲区结构
 */
typedef struct {
    int16_t data[LCD_WIDTH];  // 波形数据点
    uint16_t color;            // 波形颜色
    uint16_t bg_color;         // 背景色
    int16_t min_val;           // 最小值
    int16_t max_val;           // 最大值
    uint16_t write_index;      // 写入索引
} LCD_Waveform_t;

/* ======================== 基础函数 ======================== */

/**
 * @brief 初始化LCD
 */
void BSP_LCD_Init(void);

/**
 * @brief 复位LCD
 */
void BSP_LCD_Reset(void);

/**
 * @brief 设置背光亮度
 * @param brightness 0=关闭, 1=打开 (可扩展PWM调光)
 */
void BSP_LCD_SetBacklight(uint8_t brightness);

/**
 * @brief 设置显示方向
 * @param dir 显示方向
 */
void BSP_LCD_SetDirection(LCD_Direction_t dir);

/**
 * @brief 设置显示窗口
 * @param x0, y0 起始坐标
 * @param x1, y1 结束坐标
 */
void BSP_LCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

/**
 * @brief 清屏
 * @param color 填充颜色
 */
void BSP_LCD_Clear(uint16_t color);

/* ======================== 图形绘制 ======================== */

/**
 * @brief 画点
 * @param x, y 坐标
 * @param color 颜色
 */
void BSP_LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color);

/**
 * @brief 画线
 * @param x0, y0 起点坐标
 * @param x1, y1 终点坐标
 * @param color 颜色
 */
void BSP_LCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

/**
 * @brief 画矩形
 * @param x0, y0 左上角坐标
 * @param x1, y1 右下角坐标
 * @param color 颜色
 */
void BSP_LCD_DrawRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

/**
 * @brief 画填充矩形
 * @param x0, y0 左上角坐标
 * @param x1, y1 右下角坐标
 * @param color 颜色
 */
void BSP_LCD_FillRect(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

/**
 * @brief 画圆
 * @param x, y 圆心坐标
 * @param r 半径
 * @param color 颜色
 */
void BSP_LCD_DrawCircle(uint16_t x, uint16_t y, uint16_t r, uint16_t color);

/* ======================== 文字显示 ======================== */

/**
 * @brief 显示单个字符
 * @param x, y 坐标
 * @param ch 字符
 * @param font 字体
 * @param color 前景色
 * @param bg_color 背景色
 */
void BSP_LCD_ShowChar(uint16_t x, uint16_t y, char ch, LCD_Font_t font, 
                      uint16_t color, uint16_t bg_color);

/**
 * @brief 显示字符串
 * @param x, y 坐标
 * @param str 字符串
 * @param font 字体
 * @param color 前景色
 * @param bg_color 背景色
 */
void BSP_LCD_ShowString(uint16_t x, uint16_t y, const char *str, LCD_Font_t font,
                        uint16_t color, uint16_t bg_color);

/**
 * @brief 显示整数
 * @param x, y 坐标
 * @param num 数值
 * @param len 显示位数
 * @param font 字体
 * @param color 前景色
 * @param bg_color 背景色
 */
void BSP_LCD_ShowNum(uint16_t x, uint16_t y, int32_t num, uint8_t len, 
                     LCD_Font_t font, uint16_t color, uint16_t bg_color);

/**
 * @brief 显示浮点数
 * @param x, y 坐标
 * @param num 数值
 * @param int_len 整数位数
 * @param frac_len 小数位数
 * @param font 字体
 * @param color 前景色
 * @param bg_color 背景色
 */
void BSP_LCD_ShowFloat(uint16_t x, uint16_t y, float num, uint8_t int_len, 
                       uint8_t frac_len, LCD_Font_t font, uint16_t color, uint16_t bg_color);

/* ======================== 波形显示 ======================== */

/**
 * @brief 初始化波形缓冲区
 * @param wf 波形结构指针
 * @param min_val 最小值
 * @param max_val 最大值
 * @param color 波形颜色
 * @param bg_color 背景色
 */
void BSP_LCD_WaveformInit(LCD_Waveform_t *wf, int16_t min_val, int16_t max_val,
                          uint16_t color, uint16_t bg_color);

/**
 * @brief 添加波形数据点
 * @param wf 波形结构指针
 * @param value 数据值
 */
void BSP_LCD_WaveformAddPoint(LCD_Waveform_t *wf, int16_t value);

/**
 * @brief 绘制波形
 * @param x, y 波形区域左上角坐标
 * @param width 波形宽度
 * @param height 波形高度
 * @param wf 波形结构指针
 */
void BSP_LCD_DrawWaveform(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                          LCD_Waveform_t *wf);

/* ======================== UI辅助函数 ======================== */

/**
 * @brief RGB888转RGB565
 * @param r, g, b 分量 (0-255)
 * @return RGB565颜色值
 */
static inline uint16_t BSP_LCD_RGB(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

/**
 * @brief 绘制进度条
 * @param x, y 左上角坐标
 * @param width 总宽度
 * @param height 高度
 * @param percent 百分比 (0-100)
 * @param color 前景色
 * @param bg_color 背景色
 */
void BSP_LCD_DrawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                             uint8_t percent, uint16_t color, uint16_t bg_color);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ST7789_H */
