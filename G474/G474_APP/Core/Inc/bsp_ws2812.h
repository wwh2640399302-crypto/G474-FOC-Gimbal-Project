/**
  ******************************************************************************
  * @file           : bsp_ws2812.h
  * @brief          : WS2812 RGB LED驱动（PWM+DMA）
  ******************************************************************************
  */

#ifndef __BSP_WS2812_H
#define __BSP_WS2812_H

#include "main.h"
#include <stdint.h>

/* WS2812配置 */
#define WS2812_LED_COUNT        1
#define WS2812_BITS_PER_LED     24
#define WS2812_RESET_BITS       50
#define WS2812_BUFFER_SIZE      (WS2812_LED_COUNT * WS2812_BITS_PER_LED + WS2812_RESET_BITS)

/* PWM占空比（基于TIM4配置：Period=104, 800kHz）*/
#define WS2812_0_CODE           26      // 占空比25% (0码)
#define WS2812_1_CODE           52      // 占空比50% (1码)

/* RGB颜色结构 */
typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} WS2812_Color_t;

/* 预定义颜色 */
#define WS2812_COLOR_OFF        ((WS2812_Color_t){0, 0, 0})
#define WS2812_COLOR_RED        ((WS2812_Color_t){255, 0, 0})
#define WS2812_COLOR_GREEN      ((WS2812_Color_t){0, 255, 0})
#define WS2812_COLOR_BLUE       ((WS2812_Color_t){0, 0, 255})
#define WS2812_COLOR_YELLOW     ((WS2812_Color_t){255, 255, 0})
#define WS2812_COLOR_CYAN       ((WS2812_Color_t){0, 255, 255})
#define WS2812_COLOR_MAGENTA    ((WS2812_Color_t){255, 0, 255})
#define WS2812_COLOR_WHITE      ((WS2812_Color_t){255, 255, 255})

/* 函数声明 */

/**
 * @brief  WS2812初始化
 */
void BSP_WS2812_Init(void);

/**
 * @brief  设置LED颜色
 * @param  led_index: LED索引 (0-based)
 * @param  color: RGB颜色
 */
void BSP_WS2812_SetColor(uint8_t led_index, WS2812_Color_t color);

/**
 * @brief  刷新LED显示（启动DMA传输）
 */
void BSP_WS2812_Refresh(void);

/**
 * @brief  设置LED亮度
 * @param  brightness: 亮度 (0-255)
 */
void BSP_WS2812_SetBrightness(uint8_t brightness);

/**
 * @brief  快速设置状态颜色
 */
void BSP_WS2812_SetStatus(uint8_t status);

#endif /* __BSP_WS2812_H */
