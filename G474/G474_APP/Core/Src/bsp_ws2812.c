/**
  ******************************************************************************
  * @file           : bsp_ws2812.c
  * @brief          : WS2812驱动实现
  ******************************************************************************
  */

#include "bsp_ws2812.h"
#include "tim.h"
#include <string.h>

/* DMA缓冲区 */
static uint16_t ws2812_buffer[WS2812_BUFFER_SIZE] = {0};
static WS2812_Color_t led_colors[WS2812_LED_COUNT] = {0};
static uint8_t global_brightness = 255;

/* 私有函数 */
static void WS2812_FillBuffer(void);

/**
 * @brief  WS2812初始化
 */
void BSP_WS2812_Init(void)
{
    memset(ws2812_buffer, 0, sizeof(ws2812_buffer));
    memset(led_colors, 0, sizeof(led_colors));
    
    // 初始化为关闭状态
    BSP_WS2812_SetColor(0, WS2812_COLOR_OFF);
    BSP_WS2812_Refresh();
}

/**
 * @brief  设置LED颜色
 */
void BSP_WS2812_SetColor(uint8_t led_index, WS2812_Color_t color)
{
    if (led_index >= WS2812_LED_COUNT) return;
    
    // 应用亮度调整
    led_colors[led_index].red = (color.red * global_brightness) / 255;
    led_colors[led_index].green = (color.green * global_brightness) / 255;
    led_colors[led_index].blue = (color.blue * global_brightness) / 255;
    
    WS2812_FillBuffer();
}

/**
 * @brief  刷新LED显示
 */
void BSP_WS2812_Refresh(void)
{
    WS2812_FillBuffer();
    
    // 启动PWM+DMA传输
    HAL_TIM_PWM_Start_DMA(&htim4, TIM_CHANNEL_1, 
                         (uint32_t*)ws2812_buffer, WS2812_BUFFER_SIZE);
}

/**
 * @brief  设置亮度
 */
void BSP_WS2812_SetBrightness(uint8_t brightness)
{
    global_brightness = brightness;
}

/**
 * @brief  快速设置状态颜色
 */
void BSP_WS2812_SetStatus(uint8_t status)
{
    WS2812_Color_t color;
    
    switch (status)
    {
        case 0:  // 空闲 - 蓝色
            color = WS2812_COLOR_BLUE;
            break;
        case 1:  // 运行 - 绿色
            color = WS2812_COLOR_GREEN;
            break;
        case 2:  // 校准 - 黄色
            color = WS2812_COLOR_YELLOW;
            break;
        case 3:  // 错误 - 红色
            color = WS2812_COLOR_RED;
            break;
        default:
            color = WS2812_COLOR_OFF;
            break;
    }
    
    BSP_WS2812_SetColor(0, color);
    BSP_WS2812_Refresh();
}

/**
 * @brief  填充DMA缓冲区
 */
static void WS2812_FillBuffer(void)
{
    uint16_t buf_idx = 0;
    
    for (uint8_t led = 0; led < WS2812_LED_COUNT; led++)
    {
        // WS2812数据格式：GRB
        uint32_t color = ((uint32_t)led_colors[led].green << 16) |
                        ((uint32_t)led_colors[led].red << 8) |
                        ((uint32_t)led_colors[led].blue);
        
        // 填充24位数据（MSB first）
        for (int8_t bit = 23; bit >= 0; bit--)
        {
            if (color & (1 << bit))
                ws2812_buffer[buf_idx++] = WS2812_1_CODE;  // 1码
            else
                ws2812_buffer[buf_idx++] = WS2812_0_CODE;  // 0码
        }
    }
    
    // 填充复位码（>50μs低电平）
    for (uint16_t i = 0; i < WS2812_RESET_BITS; i++)
        ws2812_buffer[buf_idx++] = 0;
}
