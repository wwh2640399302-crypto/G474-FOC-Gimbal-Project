/**
  ******************************************************************************
  * @file           : bsp_hrtim.h
  * @brief          : HRTIM驱动 - SVPWM调制和PWM输出控制
  ******************************************************************************
  */

#ifndef __BSP_HRTIM_H
#define __BSP_HRTIM_H

#include "main.h"
#include "motor_types.h"
#include <stdint.h>
#include <stdbool.h>

/* HRTIM配置参数 */
#define HRTIM_FREQUENCY         30000.0f    // PWM频率 30kHz
#define HRTIM_PERIOD            5666        // 周期计数值
#define HRTIM_DEADTIME_RISING   68          // 上升沿死区 400ns
#define HRTIM_DEADTIME_FALLING  136         // 下降沿死区 800ns

/* 电压限制 */
#define SVPWM_MAX_MODULATION    0.95f       // 最大调制深度
#define SVPWM_MIN_DUTY          0.05f       // 最小占空比
#define SVPWM_MAX_DUTY          0.95f       // 最大占空比

/* SVPWM输出结构 */
typedef struct {
    float duty_a;       // A相占空比 (0-1)
    float duty_b;       // B相占空比 (0-1)
    float duty_c;       // C相占空比 (0-1)
    uint8_t sector;     // 当前扇区 (1-6)
} SVPWM_Output_t;

/* 函数声明 */

/**
 * @brief  HRTIM初始化
 */
void BSP_HRTIM_Init(void);

/**
 * @brief  启动HRTIM PWM输出
 */
void BSP_HRTIM_Start(void);

/**
 * @brief  停止HRTIM PWM输出
 */
void BSP_HRTIM_Stop(void);

/**
 * @brief  SVPWM调制 - 计算三相占空比
 * @param  v_alpha: Alpha轴电压
 * @param  v_beta:  Beta轴电压
 * @param  v_bus:   母线电压
 * @param  output:  输出占空比结构体
 */
void BSP_HRTIM_SVPWM(float v_alpha, float v_beta, float v_bus, SVPWM_Output_t *output);

/**
 * @brief  设置电机A三相PWM占空比
 * @param  duty_a, duty_b, duty_c: 占空比 (0-1)
 */
void BSP_HRTIM_SetMotorA_PWM(float duty_a, float duty_b, float duty_c);

/**
 * @brief  设置电机B三相PWM占空比
 * @param  duty_a, duty_b, duty_c: 占空比 (0-1)
 */
void BSP_HRTIM_SetMotorB_PWM(float duty_a, float duty_b, float duty_c);

/**
 * @brief  紧急停止电机PWM
 * @param  motor_id: 电机ID
 */
void BSP_HRTIM_EmergencyStop(Motor_ID_t motor_id);

/**
 * @brief  使能/禁用电机PWM输出
 * @param  motor_id: 电机ID
 * @param  enable: true=使能, false=禁用
 */
void BSP_HRTIM_Enable(Motor_ID_t motor_id, bool enable);

/**
 * @brief  HRTIM故障中断回调
 */
void BSP_HRTIM_FaultCallback(void);

#endif /* __BSP_HRTIM_H */
