/**
  ******************************************************************************
  * @file           : foc_control.c
  * @brief          : FOC控制算法实现
  ******************************************************************************
  */

#include "foc_control.h"
#include "bsp_hrtim.h"
#include <math.h>

/* 常量 */
#define SQRT3_DIV_2     0.866025404f

/**
 * @brief  初始化PID控制器
 */
void FOC_PID_Init(PID_Controller_t *pid, float kp, float ki, float kd, 
                  float out_max, float out_min, float int_max)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->output_max = out_max;
    pid->output_min = out_min;
    pid->integral_max = int_max;
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
}

/**
 * @brief  PID计算
 */
float FOC_PID_Calculate(PID_Controller_t *pid, float target, float current)
{
    float error = target - current;
    float p_out, i_out, d_out, output;
    
    // P项
    p_out = pid->kp * error;
    
    // I项（带抗饱和）
    pid->integral += error;
    if (pid->integral > pid->integral_max)
        pid->integral = pid->integral_max;
    else if (pid->integral < -pid->integral_max)
        pid->integral = -pid->integral_max;
    i_out = pid->ki * pid->integral;
    
    // D项
    d_out = pid->kd * (error - pid->prev_error);
    pid->prev_error = error;
    
    // 总输出
    output = p_out + i_out + d_out;
    
    // 输出限幅
    if (output > pid->output_max)
        output = pid->output_max;
    else if (output < pid->output_min)
        output = pid->output_min;
    
    return output;
}

/**
 * @brief  复位PID
 */
void FOC_PID_Reset(PID_Controller_t *pid)
{
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
}

/**
 * @brief  Clarke变换 (ABC -> αβ)
 */
void FOC_Clarke(float ia, float ib, float ic, float *i_alpha, float *i_beta)
{
    *i_alpha = ia;
    *i_beta = (ia + 2.0f * ib) * 0.577350269f;  // 1/sqrt(3)
}

/**
 * @brief  Park变换 (αβ -> dq)
 */
void FOC_Park(float i_alpha, float i_beta, float angle, float *i_d, float *i_q)
{
    float cos_a, sin_a;
    
    // 计算三角函数
    cos_a = cosf(angle);
    sin_a = sinf(angle);
    
    *i_d = i_alpha * cos_a + i_beta * sin_a;
    *i_q = -i_alpha * sin_a + i_beta * cos_a;
}

/**
 * @brief  反Park变换 (dq -> αβ)
 */
void FOC_InvPark(float v_d, float v_q, float angle, float *v_alpha, float *v_beta)
{
    float cos_a, sin_a;
    
    cos_a = cosf(angle);
    sin_a = sinf(angle);
    
    *v_alpha = v_d * cos_a - v_q * sin_a;
    *v_beta = v_d * sin_a + v_q * cos_a;
}

/**
 * @brief  FOC控制器初始化
 */
void FOC_Controller_Init(FOC_Controller_t *foc)
{
    // 初始化电流环PID (典型值：Kp=0.5, Ki=50, Kd=0)
    FOC_PID_Init(&foc->pid_id, 0.5f, 50.0f, 0.0f, 12.0f, -12.0f, 100.0f);
    FOC_PID_Init(&foc->pid_iq, 0.5f, 50.0f, 0.0f, 12.0f, -12.0f, 100.0f);
    
    // 初始化速度环PID (典型值：Kp=0.1, Ki=0.5, Kd=0.001)
    FOC_PID_Init(&foc->pid_speed, 0.1f, 0.5f, 0.001f, 5.0f, -5.0f, 10.0f);
    
    // 初始化位置环PID (典型值：Kp=5.0, Ki=0, Kd=0.1)
    FOC_PID_Init(&foc->pid_position, 5.0f, 0.0f, 0.1f, 50.0f, -50.0f, 0.0f);
    
    foc->enabled = false;
    foc->control_mode = 0;  // 默认电流环模式
}

/**
 * @brief  FOC主控制循环
 */
void FOC_Controller_Update(FOC_Controller_t *foc, float ia, float ib, float ic, 
                           float angle, float vbus)
{
    if (!foc->enabled) {
        // 禁用状态，输出零电压
        foc->duty_a = foc->duty_b = foc->duty_c = 0.5f;
        return;
    }
    
    SVPWM_Output_t svpwm_out;
    float v_d, v_q;
    
    // 1. Clarke变换
    FOC_Clarke(ia, ib, ic, &foc->i_alpha, &foc->i_beta);
    
    // 2. Park变换
    foc->electrical_angle = angle;  // 电角度 = 机械角度 * 极对数
    FOC_Park(foc->i_alpha, foc->i_beta, foc->electrical_angle, 
             &foc->i_d, &foc->i_q);
    
    // 3. 电流环PID控制
    v_d = FOC_PID_Calculate(&foc->pid_id, foc->target_id, foc->i_d);
    v_q = FOC_PID_Calculate(&foc->pid_iq, foc->target_iq, foc->i_q);
    
    // 4. 反Park变换
    FOC_InvPark(v_d, v_q, foc->electrical_angle, &foc->v_alpha, &foc->v_beta);
    
    // 5. SVPWM调制
    BSP_HRTIM_SVPWM(foc->v_alpha, foc->v_beta, vbus, &svpwm_out);
    
    // 6. 输出PWM
    foc->duty_a = svpwm_out.duty_a;
    foc->duty_b = svpwm_out.duty_b;
    foc->duty_c = svpwm_out.duty_c;
}
