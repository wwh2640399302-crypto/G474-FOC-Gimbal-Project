/**
 ******************************************************************************
 * @file    app_ui.h
 * @brief   用户界面和通信协议集成头文件
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 */

#ifndef __APP_UI_H
#define __APP_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"
#include <stdint.h>

/**
 * @brief 初始化UI
 */
void App_UI_Init(void);

/**
 * @brief 更新UI显示 (在main循环中周期调用)
 * @note 内部会自动调用BSP_EC11_Process()
 */
void App_UI_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_UI_H */
