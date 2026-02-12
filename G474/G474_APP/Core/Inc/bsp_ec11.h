/**
 ******************************************************************************
 * @file    bsp_ec11.h
 * @brief   EC11旋转编码器驱动头文件
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 * 
 * 硬件连接:
 *   - CCW (A相): PB4 → TIM3_CH1 (正交编码器输入)
 *   - CW (B相):  PB5 → TIM3_CH2 (正交编码器输入)
 *   - PRESS:     PB7 → GPIO输入 (带上拉，按下为低电平)
 * 
 * 使用方法:
 *   1. 调用 BSP_EC11_Init() 初始化
 *   2. 在主循环中调用 BSP_EC11_Process() 处理旋转和按键
 *   3. 实现回调函数处理事件
 * 
 ******************************************************************************
 */

#ifndef __BSP_EC11_H
#define __BSP_EC11_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"
#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* ======================== 配置参数 ======================== */

#define EC11_DEBOUNCE_TIME_MS   20      // 按键消抖时间
#define EC11_LONG_PRESS_TIME_MS 1000    // 长按时间阈值
#define EC11_ENCODER_PPR        4       // 每圈脉冲数（根据编码器规格修改）

/* ======================== 事件类型 ======================== */

typedef enum {
    EC11_EVENT_NONE = 0,        // 无事件
    EC11_EVENT_ROTATE_CW,       // 顺时针旋转
    EC11_EVENT_ROTATE_CCW,      // 逆时针旋转
    EC11_EVENT_PRESS_SHORT,     // 短按
    EC11_EVENT_PRESS_LONG,      // 长按
    EC11_EVENT_PRESS_DOWN,      // 按下
    EC11_EVENT_PRESS_UP         // 释放
} EC11_Event_t;

/* ======================== 按键状态 ======================== */

typedef enum {
    EC11_KEY_IDLE = 0,          // 空闲
    EC11_KEY_DEBOUNCE,          // 消抖中
    EC11_KEY_PRESSED,           // 已按下
    EC11_KEY_LONG_PRESS         // 长按中
} EC11_KeyState_t;

/* ======================== 数据结构 ======================== */

typedef struct {
    TIM_HandleTypeDef *htim;    // TIM3句柄
    
    // 旋转编码器
    int32_t count;              // 累计计数
    int32_t last_count;         // 上次计数
    int8_t direction;           // 旋转方向 (+1/-1/0)
    
    // 按键状态
    EC11_KeyState_t key_state;  // 按键状态
    uint32_t press_time;        // 按下时间戳
    uint32_t debounce_time;     // 消抖时间戳
    bool key_pressed;           // 当前按键状态
    bool long_press_triggered;  // 长按已触发标志
    
} EC11_Handle_t;

/* ======================== 函数声明 ======================== */

/**
 * @brief 初始化EC11
 * @param htim TIM3句柄
 */
void BSP_EC11_Init(TIM_HandleTypeDef *htim);

/**
 * @brief EC11处理函数 (在main循环中周期调用)
 * @note 建议调用频率: 10-50Hz
 */
void BSP_EC11_Process(void);

/**
 * @brief 获取旋转计数值
 * @return 累计计数
 */
int32_t BSP_EC11_GetCount(void);

/**
 * @brief 复位计数值
 */
void BSP_EC11_ResetCount(void);

/**
 * @brief 获取旋转方向
 * @return +1=顺时针, -1=逆时针, 0=未旋转
 */
int8_t BSP_EC11_GetDirection(void);

/**
 * @brief 获取按键状态
 * @return true=按下, false=释放
 */
bool BSP_EC11_IsPressed(void);

/* ======================== 事件回调 (用户实现) ======================== */

/**
 * @brief 旋转事件回调
 * @param direction +1=顺时针, -1=逆时针
 * @param count 当前累计计数
 */
void EC11_RotateCallback(int8_t direction, int32_t count);

/**
 * @brief 短按事件回调
 */
void EC11_ShortPressCallback(void);

/**
 * @brief 长按事件回调
 */
void EC11_LongPressCallback(void);

/**
 * @brief 按键按下回调
 */
void EC11_PressDownCallback(void);

/**
 * @brief 按键释放回调
 */
void EC11_PressUpCallback(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_EC11_H */
