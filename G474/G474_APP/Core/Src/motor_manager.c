/**
  ******************************************************************************
  * @file           : motor_manager.c
  * @brief          : 双电机管理系统实现
  ******************************************************************************
  */

#include "motor_manager.h"
#include "bsp_adc.h"
#include "bsp_hrtim.h"
#include "bsp_mt6825.h"
#include <string.h>
#include <math.h>

/* 默认电机参数 */
static const Motor_Params_t DEFAULT_MOTOR_PARAMS = {
    .pole_pairs = 7,            // 7对极
    .rated_current = 2.0f,      // 2A额定电流
    .max_current = 5.0f,        // 5A最大电流
    .max_speed = 3000.0f,       // 3000RPM
    .resistance = 0.5f,         // 0.5Ω
    .inductance = 0.0001f       // 100μH
};

/* 全局电机实例 */
Motor_Instance_t g_motor_a;
Motor_Instance_t g_motor_b;

/* 私有变量 */
static uint32_t slow_task_counter = 0;

/* 私有函数 */
static void Motor_Instance_Init(Motor_Instance_t *motor, Motor_ID_t id, MT6825_Data_t *encoder);
static void Motor_CheckProtection(Motor_Instance_t *motor);

/**
 * @brief  电机管理器初始化
 */
void Motor_Manager_Init(void)
{
    // 初始化电机A
    Motor_Instance_Init(&g_motor_a, MOTOR_A, &g_encoder_a_data);
    
    // 初始化电机B
    Motor_Instance_Init(&g_motor_b, MOTOR_B, &g_encoder_b_data);
}

/**
 * @brief  初始化电机实例
 */
static void Motor_Instance_Init(Motor_Instance_t *motor, Motor_ID_t id, MT6825_Data_t *encoder)
{
    memset(motor, 0, sizeof(Motor_Instance_t));
    
    motor->id = id;
    motor->state = MOTOR_STATE_IDLE;
    motor->params = DEFAULT_MOTOR_PARAMS;
    motor->encoder = encoder;
    
    // 初始化FOC控制器
    FOC_Controller_Init(&motor->foc);
    motor->foc.enabled = false;
}

/**
 * @brief  启动电机
 */
void Motor_Start(Motor_Instance_t *motor)
{
    if (motor->state == MOTOR_STATE_IDLE)
    {
        motor->state = MOTOR_STATE_RUNNING;
        motor->foc.enabled = true;
        BSP_HRTIM_Enable(motor->id, true);
    }
}

/**
 * @brief  停止电机
 */
void Motor_Stop(Motor_Instance_t *motor)
{
    motor->state = MOTOR_STATE_IDLE;
    motor->foc.enabled = false;
    BSP_HRTIM_Enable(motor->id, false);
    BSP_HRTIM_EmergencyStop(motor->id);
}

/**
 * @brief  设置电机电流目标值
 */
void Motor_SetCurrent(Motor_Instance_t *motor, float iq_target)
{
    motor->foc.control_mode = 0;  // 电流环模式
    motor->foc.target_id = 0.0f;
    motor->foc.target_iq = iq_target;
}

/**
 * @brief  设置电机速度目标值
 */
void Motor_SetSpeed(Motor_Instance_t *motor, float speed_rpm)
{
    motor->foc.control_mode = 1;  // 速度环模式
    motor->foc.target_speed = speed_rpm;
}

/**
 * @brief  设置电机位置目标值
 */
void Motor_SetPosition(Motor_Instance_t *motor, float position_rad)
{
    motor->foc.control_mode = 2;  // 位置环模式
    motor->foc.target_position = position_rad;
}

/**
 * @brief  电机控制模式切换
 */
void Motor_SetControlMode(Motor_Instance_t *motor, uint8_t mode)
{
    motor->foc.control_mode = mode;
    
    // 复位所有PID
    FOC_PID_Reset(&motor->foc.pid_id);
    FOC_PID_Reset(&motor->foc.pid_iq);
    FOC_PID_Reset(&motor->foc.pid_speed);
    FOC_PID_Reset(&motor->foc.pid_position);
}

/**
 * @brief  电机更新任务（30kHz，在ADC中断中调用）
 */
void Motor_Update_Task(void)
{
    float vbus = BSP_ADC_GetVbus();
    
    // 更新电机A
    if (g_motor_a.state == MOTOR_STATE_RUNNING)
    {
        BSP_ADC_GetMotorA_Current(&g_motor_a.current_ia, 
                                  &g_motor_a.current_ib, 
                                  &g_motor_a.current_ic);
        
        g_motor_a.position_rad = g_motor_a.encoder->angle_rad;
        
        FOC_Controller_Update(&g_motor_a.foc,
                             g_motor_a.current_ia,
                             g_motor_a.current_ib,
                             g_motor_a.current_ic,
                             g_motor_a.position_rad * g_motor_a.params.pole_pairs,
                             vbus);
        
        BSP_HRTIM_SetMotorA_PWM(g_motor_a.foc.duty_a, 
                                g_motor_a.foc.duty_b, 
                                g_motor_a.foc.duty_c);
    }
    
    // 更新电机B
    if (g_motor_b.state == MOTOR_STATE_RUNNING)
    {
        BSP_ADC_GetMotorB_Current(&g_motor_b.current_ia, 
                                  &g_motor_b.current_ib, 
                                  &g_motor_b.current_ic);
        
        g_motor_b.position_rad = g_motor_b.encoder->angle_rad;
        
        FOC_Controller_Update(&g_motor_b.foc,
                             g_motor_b.current_ia,
                             g_motor_b.current_ib,
                             g_motor_b.current_ic,
                             g_motor_b.position_rad * g_motor_b.params.pole_pairs,
                             vbus);
        
        BSP_HRTIM_SetMotorB_PWM(g_motor_b.foc.duty_a, 
                                g_motor_b.foc.duty_b, 
                                g_motor_b.foc.duty_c);
    }
    
    slow_task_counter++;
}

/**
 * @brief  电机慢速任务（1kHz）
 */
void Motor_SlowTask(void)
{
    // 速度计算
    g_motor_a.speed_rpm = g_motor_a.encoder->speed_rpm;
    g_motor_b.speed_rpm = g_motor_b.encoder->speed_rpm;
    
    // 保护检测
    Motor_CheckProtection(&g_motor_a);
    Motor_CheckProtection(&g_motor_b);
    
    // 速度环和位置环控制
    if (g_motor_a.foc.control_mode == 1)  // 速度环
    {
        float iq_out = FOC_PID_Calculate(&g_motor_a.foc.pid_speed,
                                         g_motor_a.foc.target_speed,
                                         g_motor_a.speed_rpm);
        g_motor_a.foc.target_iq = iq_out;
    }
    else if (g_motor_a.foc.control_mode == 2)  // 位置环
    {
        float speed_out = FOC_PID_Calculate(&g_motor_a.foc.pid_position,
                                            g_motor_a.foc.target_position,
                                            g_motor_a.position_rad);
        g_motor_a.foc.target_speed = speed_out;
    }
    
    // 同样处理电机B
    if (g_motor_b.foc.control_mode == 1)
    {
        float iq_out = FOC_PID_Calculate(&g_motor_b.foc.pid_speed,
                                         g_motor_b.foc.target_speed,
                                         g_motor_b.speed_rpm);
        g_motor_b.foc.target_iq = iq_out;
    }
    else if (g_motor_b.foc.control_mode == 2)
    {
        float speed_out = FOC_PID_Calculate(&g_motor_b.foc.pid_position,
                                            g_motor_b.foc.target_position,
                                            g_motor_b.position_rad);
        g_motor_b.foc.target_speed = speed_out;
    }
}

/**
 * @brief  检查电机保护
 */
static void Motor_CheckProtection(Motor_Instance_t *motor)
{
    // 过流保护
    float i_rms = sqrtf((motor->current_ia * motor->current_ia + 
                         motor->current_ib * motor->current_ib + 
                         motor->current_ic * motor->current_ic) / 3.0f);
    
    if (i_rms > motor->params.max_current)
    {
        motor->overcurrent_flag = true;
        motor->fault_flag = true;
        Motor_Stop(motor);
    }
    
    // 超速保护
    if (fabsf(motor->speed_rpm) > motor->params.max_speed)
    {
        motor->overspeed_flag = true;
        motor->fault_flag = true;
        Motor_Stop(motor);
    }
}

/**
 * @brief  获取电机状态字符串
 */
const char* Motor_GetStateString(Motor_State_t state)
{
    switch (state)
    {
        case MOTOR_STATE_IDLE:        return "IDLE";
        case MOTOR_STATE_CALIBRATING: return "CALIB";
        case MOTOR_STATE_RUNNING:     return "RUN";
        case MOTOR_STATE_ERROR:       return "ERROR";
        default:                      return "UNKN";
    }
}

/**
 * @brief  电机控制主循环
 */
void Motor_ControlLoop(void)
{
    // 由HRTIM中断调用，更新FOC控制
    Motor_Update_Task();
}

/**
 * @brief  获取电机状态
 */
Motor_Instance_t* Motor_GetStatus(Motor_ID_t motor_id)
{
    if (motor_id == MOTOR_A) {
        return &g_motor_a;
    } else {
        return &g_motor_b;
    }
}

/**
 * @brief  启用电机
 */
void Motor_Enable(Motor_ID_t motor_id)
{
    Motor_Instance_t *motor = Motor_GetStatus(motor_id);
    Motor_Start(motor);
}

/**
 * @brief  禁用电机
 */
void Motor_Disable(Motor_ID_t motor_id)
{
    Motor_Instance_t *motor = Motor_GetStatus(motor_id);
    Motor_Stop(motor);
}

/**
 * @brief  设置电机控制模式（通过ID）
 */
void Motor_SetMode(Motor_ID_t motor_id, Motor_ControlMode_t mode)
{
    Motor_Instance_t *motor = Motor_GetStatus(motor_id);
    Motor_SetControlMode(motor, (uint8_t)mode);
}

/**
 * @brief  设置电机目标值（通过ID）
 */
void Motor_SetTarget(Motor_ID_t motor_id, float target)
{
    Motor_Instance_t *motor = Motor_GetStatus(motor_id);
    
    // 根据当前控制模式设置目标值
    switch (motor->foc.control_mode) {
        case MODE_CURRENT:
            Motor_SetCurrent(motor, target);
            break;
        case MODE_SPEED:
            Motor_SetSpeed(motor, target);
            break;
        case MODE_POSITION:
            Motor_SetPosition(motor, target);
            break;
    }
}
