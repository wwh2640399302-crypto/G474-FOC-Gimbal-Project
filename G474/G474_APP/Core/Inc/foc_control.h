/**
  ******************************************************************************
  * @file           : foc_control.h
  * @brief          : FOC控制算法核心
  ******************************************************************************
  */

#ifndef __FOC_CONTROL_H
#define __FOC_CONTROL_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* PID控制器结构 */
typedef struct {
    float kp;               // 比例系数
    float ki;               // 积分系数
    float kd;               // 微分系数
    float integral;         // 积分累积
    float prev_error;       // 上次误差
    float output_max;       // 输出上限
    float output_min;       // 输出下限
    float integral_max;     // 积分限幅
} PID_Controller_t;

/* FOC控制器结构 */
typedef struct {
    // 电角度
    float electrical_angle;
    
    // Clarke变换输出
    float i_alpha;
    float i_beta;
    
    // Park变换输出
    float i_d;
    float i_q;
    
    // PID控制器
    PID_Controller_t pid_id;       // d轴电流环
    PID_Controller_t pid_iq;       // q轴电流环
    PID_Controller_t pid_speed;    // 速度环
    PID_Controller_t pid_position; // 位置环
    
    // 控制目标值
    float target_id;
    float target_iq;
    float target_speed;
    float target_position;
    
    // 反Park变换输出
    float v_alpha;
    float v_beta;
    
    // SVPWM占空比
    float duty_a;
    float duty_b;
    float duty_c;
    
    // 状态标志
    bool enabled;
    uint8_t control_mode;  // 0=电流环, 1=速度环, 2=位置环
} FOC_Controller_t;

/* 函数声明 */

/**
 * @brief  初始化PID控制器
 */
void FOC_PID_Init(PID_Controller_t *pid, float kp, float ki, float kd, 
                  float out_max, float out_min, float int_max);

/**
 * @brief  PID计算
 */
float FOC_PID_Calculate(PID_Controller_t *pid, float target, float current);

/**
 * @brief  复位PID
 */
void FOC_PID_Reset(PID_Controller_t *pid);

/**
 * @brief  Clarke变换 (ABC -> αβ)
 */
void FOC_Clarke(float ia, float ib, float ic, float *i_alpha, float *i_beta);

/**
 * @brief  Park变换 (αβ -> dq)
 */
void FOC_Park(float i_alpha, float i_beta, float angle, float *i_d, float *i_q);

/**
 * @brief  反Park变换 (dq -> αβ)
 */
void FOC_InvPark(float v_d, float v_q, float angle, float *v_alpha, float *v_beta);

/**
 * @brief  FOC控制器初始化
 */
void FOC_Controller_Init(FOC_Controller_t *foc);

/**
 * @brief  FOC主控制循环（在ADC中断中调用）
 */
void FOC_Controller_Update(FOC_Controller_t *foc, float ia, float ib, float ic, 
                           float angle, float vbus);

#endif /* __FOC_CONTROL_H */
