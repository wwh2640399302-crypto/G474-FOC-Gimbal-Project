/**
  ******************************************************************************
  * @file           : app_main.h
  * @brief          : 应用主控制头文件
  ******************************************************************************
  */

#ifndef __APP_MAIN_H
#define __APP_MAIN_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* 系统状态 */
typedef enum {
    SYS_STATE_INIT = 0,
    SYS_STATE_CALIBRATING,
    SYS_STATE_IDLE,
    SYS_STATE_RUNNING,
    SYS_STATE_ERROR
} System_State_t;

/* 全局系统状态 */
extern System_State_t g_system_state;

/* 任务计数器 */
extern uint32_t g_foc_task_counter;
extern uint32_t g_speed_task_counter;
extern uint32_t g_ui_task_counter;

/* 函数声明 */

/**
 * @brief  应用层初始化
 */
void App_Init(void);

/**
 * @brief  FOC控制任务（30kHz，在ADC中断中调用）
 */
void App_FOC_Task(void);

/**
 * @brief  速度控制任务（1kHz）
 */
void App_Speed_Task(void);

/**
 * @brief  位置控制任务（500Hz）
 */
void App_Position_Task(void);

/**
 * @brief  UI更新任务（20Hz）
 */
void App_UI_Task(void);

/**
 * @brief  通信处理任务（异步）
 */
void App_Communication_Task(void);

/**
 * @brief  系统状态机更新
 */
void App_StateMachine_Update(void);

/**
 * @brief  系统错误处理
 */
void App_Error_Handler(void);

#endif /* __APP_MAIN_H */
