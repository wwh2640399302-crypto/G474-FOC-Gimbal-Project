/**
 ******************************************************************************
 * @file    bsp_ec11.c
 * @brief   EC11旋转编码器驱动实现
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 */

#include "bsp_ec11.h"
#include "tim.h"
#include <stdlib.h>

/* ======================== 内部变量 ======================== */

static EC11_Handle_t s_ec11;

/* ======================== 初始化函数 ======================== */

void BSP_EC11_Init(TIM_HandleTypeDef *htim)
{
    s_ec11.htim = htim;
    s_ec11.count = 0;
    s_ec11.last_count = 0;
    s_ec11.direction = 0;
    s_ec11.key_state = EC11_KEY_IDLE;
    s_ec11.press_time = 0;
    s_ec11.debounce_time = 0;
    s_ec11.key_pressed = false;
    s_ec11.long_press_triggered = false;
    
    // 启动TIM3正交编码器模式
    HAL_TIM_Encoder_Start(htim, TIM_CHANNEL_ALL);
    
    // 设置初始计数值为中间值，避免溢出
    __HAL_TIM_SET_COUNTER(htim, 32768);
    s_ec11.count = 0;
    s_ec11.last_count = 32768;
}

/* ======================== 处理函数 ======================== */

void BSP_EC11_Process(void)
{
    uint32_t tick = HAL_GetTick();
    
    // ======== 处理旋转编码器 ========
    uint16_t current_timer_count = __HAL_TIM_GET_COUNTER(s_ec11.htim);
    int16_t delta = (int16_t)(current_timer_count - s_ec11.last_count);
    
    if (delta != 0) {
        s_ec11.count += delta;
        s_ec11.last_count = current_timer_count;
        
        // 确定旋转方向
        if (delta > 0) {
            s_ec11.direction = 1;  // 顺时针
            EC11_RotateCallback(1, s_ec11.count);
        } else {
            s_ec11.direction = -1;  // 逆时针
            EC11_RotateCallback(-1, s_ec11.count);
        }
        
        // 防止定时器计数溢出，重置到中间值
        if (current_timer_count < 10000 || current_timer_count > 55000) {
            __HAL_TIM_SET_COUNTER(s_ec11.htim, 32768);
            s_ec11.last_count = 32768;
        }
    } else {
        s_ec11.direction = 0;
    }
    
    // ======== 处理按键 ========
    bool current_key = (HAL_GPIO_ReadPin(PRESS_GPIO_Port, PRESS_Pin) == GPIO_PIN_RESET);
    
    switch (s_ec11.key_state) {
        case EC11_KEY_IDLE:
            if (current_key) {
                // 检测到按下，进入消抖状态
                s_ec11.key_state = EC11_KEY_DEBOUNCE;
                s_ec11.debounce_time = tick;
            }
            break;
            
        case EC11_KEY_DEBOUNCE:
            if (tick - s_ec11.debounce_time >= EC11_DEBOUNCE_TIME_MS) {
                if (current_key) {
                    // 消抖后仍为按下，确认按下
                    s_ec11.key_state = EC11_KEY_PRESSED;
                    s_ec11.key_pressed = true;
                    s_ec11.press_time = tick;
                    s_ec11.long_press_triggered = false;
                    EC11_PressDownCallback();
                } else {
                    // 消抖期间释放，返回空闲
                    s_ec11.key_state = EC11_KEY_IDLE;
                }
            }
            break;
            
        case EC11_KEY_PRESSED:
            if (!current_key) {
                // 按键释放
                s_ec11.key_state = EC11_KEY_IDLE;
                s_ec11.key_pressed = false;
                
                uint32_t press_duration = tick - s_ec11.press_time;
                
                EC11_PressUpCallback();
                
                // 判断是短按还是长按
                if (!s_ec11.long_press_triggered) {
                    if (press_duration < EC11_LONG_PRESS_TIME_MS) {
                        EC11_ShortPressCallback();
                    }
                }
            } else {
                // 检测长按
                if (!s_ec11.long_press_triggered) {
                    if (tick - s_ec11.press_time >= EC11_LONG_PRESS_TIME_MS) {
                        s_ec11.key_state = EC11_KEY_LONG_PRESS;
                        s_ec11.long_press_triggered = true;
                        EC11_LongPressCallback();
                    }
                }
            }
            break;
            
        case EC11_KEY_LONG_PRESS:
            if (!current_key) {
                // 长按后释放
                s_ec11.key_state = EC11_KEY_IDLE;
                s_ec11.key_pressed = false;
                EC11_PressUpCallback();
            }
            break;
            
        default:
            s_ec11.key_state = EC11_KEY_IDLE;
            break;
    }
}

/* ======================== 获取状态函数 ======================== */

int32_t BSP_EC11_GetCount(void)
{
    return s_ec11.count;
}

void BSP_EC11_ResetCount(void)
{
    s_ec11.count = 0;
}

int8_t BSP_EC11_GetDirection(void)
{
    return s_ec11.direction;
}

bool BSP_EC11_IsPressed(void)
{
    return s_ec11.key_pressed;
}

/* ======================== 弱定义回调函数 ======================== */

__weak void EC11_RotateCallback(int8_t direction, int32_t count)
{
    // 用户可以在app_ui.c中重新实现
}

__weak void EC11_ShortPressCallback(void)
{
    // 用户可以在app_ui.c中重新实现
}

__weak void EC11_LongPressCallback(void)
{
    // 用户可以在app_ui.c中重新实现
}

__weak void EC11_PressDownCallback(void)
{
    // 用户可以在app_ui.c中重新实现
}

__weak void EC11_PressUpCallback(void)
{
    // 用户可以在app_ui.c中重新实现
}
