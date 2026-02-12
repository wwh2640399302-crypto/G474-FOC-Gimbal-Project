/**
  ******************************************************************************
  * @file           : app_main.c
  * @brief          : 应用主控制实现
  ******************************************************************************
  */

#include "app_main.h"
#include "bsp_adc.h"
#include "bsp_hrtim.h"
#include "bsp_mt6825.h"
#include "bsp_ws2812.h"
#include "motor_manager.h"
#include "system_config.h"

/* 全局变量 */
System_State_t g_system_state = SYS_STATE_INIT;
uint32_t g_foc_task_counter = 0;
uint32_t g_speed_task_counter = 0;
uint32_t g_ui_task_counter = 0;

/* 私有变量 */
static uint32_t speed_task_prescaler = 0;
static uint32_t position_task_prescaler = 0;
static uint32_t ui_task_prescaler = 0;

/**
 * @brief  应用层初始化
 */
void App_Init(void)
{
    g_system_state = SYS_STATE_INIT;
    
    // 1. BSP层初始化
    BSP_ADC_Init();
    BSP_HRTIM_Init();
    BSP_MT6825_Init();
    BSP_WS2812_Init();
    
    // 2. 应用层初始化
    Motor_Manager_Init();
    
    // 3. 状态灯初始化（蓝色-空闲）
    BSP_WS2812_SetStatus(0);
    
    // 4. 电流零点校准
    g_system_state = SYS_STATE_CALIBRATING;
    BSP_WS2812_SetStatus(2);  // 黄色-校准中
    
    HAL_Delay(100);  // 等待系统稳定
    
    if (!BSP_ADC_CalibrateCurrentOffset(1000))
    {
        g_system_state = SYS_STATE_ERROR;
        BSP_WS2812_SetStatus(3);  // 红色-错误
        return;
    }
    
    // 5. 启动HRTIM和ADC
    BSP_HRTIM_Start();
    BSP_ADC_Start();
    
    // 6. 进入空闲状态
    g_system_state = SYS_STATE_IDLE;
    BSP_WS2812_SetStatus(0);  // 蓝色-空闲
}

/**
 * @brief  FOC控制任务（30kHz）
 * @note   在ADC3注入转换完成中断中调用
 */
void App_FOC_Task(void)
{
    g_foc_task_counter++;
    
    // 调用电机管理器的快速更新任务
    Motor_Update_Task();
    
    // 1kHz任务分频（30kHz / 30 = 1kHz）
    if (++speed_task_prescaler >= 30)
    {
        speed_task_prescaler = 0;
        App_Speed_Task();
    }
    
    // 500Hz任务分频（30kHz / 60 = 500Hz）
    if (++position_task_prescaler >= 60)
    {
        position_task_prescaler = 0;
        App_Position_Task();
    }
    
    // 20Hz UI任务分频（30kHz / 1500 = 20Hz）
    if (++ui_task_prescaler >= 1500)
    {
        ui_task_prescaler = 0;
        g_ui_task_counter++;
    }
}

/**
 * @brief  速度控制任务（1kHz）
 */
void App_Speed_Task(void)
{
    g_speed_task_counter++;
    
    // 读取编码器速度
    BSP_MT6825_CalculateSpeed(MT6825_ENCODER_A);
    BSP_MT6825_CalculateSpeed(MT6825_ENCODER_B);
    
    // 调用电机管理器的慢速任务
    Motor_SlowTask();
}

/**
 * @brief  位置控制任务（500Hz）
 */
void App_Position_Task(void)
{
    // 读取编码器位置（如果使用阻塞方式）
    // BSP_MT6825_ReadAngle(MT6825_ENCODER_A);
    // BSP_MT6825_ReadAngle(MT6825_ENCODER_B);
    
    // 位置环控制已在Motor_SlowTask中处理
}

/**
 * @brief  UI更新任务（20Hz）
 * @note   在主循环中调用
 */
void App_UI_Task(void)
{
    // TODO: 更新LCD显示
    // TODO: 处理EC11编码器输入
    
    // 更新状态灯
    if (g_motor_a.state == MOTOR_STATE_RUNNING || 
        g_motor_b.state == MOTOR_STATE_RUNNING)
    {
        BSP_WS2812_SetStatus(1);  // 绿色-运行
    }
    else if (g_motor_a.fault_flag || g_motor_b.fault_flag)
    {
        BSP_WS2812_SetStatus(3);  // 红色-故障
    }
    else
    {
        BSP_WS2812_SetStatus(0);  // 蓝色-空闲
    }
}

/**
 * @brief  通信处理任务
 */
void App_Communication_Task(void)
{
    // TODO: 处理串口命令
    // TODO: 发送遥测数据
}

/**
 * @brief  系统状态机更新
 */
void App_StateMachine_Update(void)
{
    switch (g_system_state)
    {
        case SYS_STATE_INIT:
            // 初始化状态，等待完成
            break;
            
        case SYS_STATE_CALIBRATING:
            // 校准状态
            break;
            
        case SYS_STATE_IDLE:
            // 空闲状态，等待命令
            break;
            
        case SYS_STATE_RUNNING:
            // 运行状态
            break;
            
        case SYS_STATE_ERROR:
            // 错误状态，停止所有电机
            Motor_Stop(&g_motor_a);
            Motor_Stop(&g_motor_b);
            break;
            
        default:
            g_system_state = SYS_STATE_ERROR;
            break;
    }
}

/**
 * @brief  系统错误处理
 */
void App_Error_Handler(void)
{
    g_system_state = SYS_STATE_ERROR;
    
    // 紧急停止所有电机
    Motor_Stop(&g_motor_a);
    Motor_Stop(&g_motor_b);
    BSP_HRTIM_EmergencyStop(MOTOR_A);
    BSP_HRTIM_EmergencyStop(MOTOR_B);
    
    // 设置错误状态灯
    BSP_WS2812_SetStatus(3);
    
    // 死循环等待复位
    while (1)
    {
        HAL_Delay(500);
        // 可以添加闪烁效果
    }
}
