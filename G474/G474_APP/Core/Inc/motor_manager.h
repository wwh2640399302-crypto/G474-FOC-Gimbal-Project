/**
  ******************************************************************************
  * @file           : motor_manager.h
  * @brief          : 双电机管理系统
  ******************************************************************************
  */

#ifndef __MOTOR_MANAGER_H
#define __MOTOR_MANAGER_H

#include "main.h"
#include "motor_types.h"
#include "foc_control.h"
#include "bsp_mt6825.h"
#include <stdint.h>
#include <stdbool.h>

/* 控制模式枚举 */
typedef enum {
    MODE_CURRENT = 0,
    MODE_SPEED = 1,
    MODE_POSITION = 2
} Motor_ControlMode_t;

/* 电机参数 */
typedef struct {
    uint8_t pole_pairs;         // 极对数
    float rated_current;        // 额定电流(A)
    float max_current;          // 最大电流(A)
    float max_speed;            // 最大转速(RPM)
    float resistance;           // 相电阻(Ω)
    float inductance;           // 相电感(H)
} Motor_Params_t;

/* 电机状态 */
typedef enum {
    MOTOR_STATE_IDLE = 0,       // 空闲
    MOTOR_STATE_CALIBRATING,    // 校准中
    MOTOR_STATE_RUNNING,        // 运行中
    MOTOR_STATE_ERROR           // 错误
} Motor_State_t;

/* 电机实例 */
typedef struct {
    Motor_ID_t id;
    Motor_State_t state;
    Motor_Params_t params;
    FOC_Controller_t foc;
    MT6825_Data_t *encoder;
    
    // 实时数据
    float current_ia;
    float current_ib;
    float current_ic;
    float speed_rpm;
    float position_rad;
    float temperature;
    
    // 保护标志
    bool overcurrent_flag;
    bool overspeed_flag;
    bool fault_flag;
    
    uint32_t tick_count;
} Motor_Instance_t;

/* 全局电机实例 */
extern Motor_Instance_t g_motor_a;
extern Motor_Instance_t g_motor_b;

/* 函数声明 */

/**
 * @brief  电机管理器初始化
 */
void Motor_Manager_Init(void);

/**
 * @brief  启动电机
 * @param  motor: 电机实例指针
 */
void Motor_Start(Motor_Instance_t *motor);

/**
 * @brief  停止电机
 * @param  motor: 电机实例指针
 */
void Motor_Stop(Motor_Instance_t *motor);

/**
 * @brief  设置电机电流目标值
 * @param  motor: 电机实例指针
 * @param  iq_target: q轴电流目标(A)
 */
void Motor_SetCurrent(Motor_Instance_t *motor, float iq_target);

/**
 * @brief  设置电机速度目标值
 * @param  motor: 电机实例指针
 * @param  speed_rpm: 速度目标(RPM)
 */
void Motor_SetSpeed(Motor_Instance_t *motor, float speed_rpm);

/**
 * @brief  设置电机位置目标值
 * @param  motor: 电机实例指针
 * @param  position_rad: 位置目标(弧度)
 */
void Motor_SetPosition(Motor_Instance_t *motor, float position_rad);

/**
 * @brief  电机控制模式切换
 * @param  motor: 电机实例指针
 * @param  mode: 0=电流, 1=速度, 2=位置
 */
void Motor_SetControlMode(Motor_Instance_t *motor, uint8_t mode);

/**
 * @brief  启用电机
 * @param  motor_id: 电机ID
 */
void Motor_Enable(Motor_ID_t motor_id);

/**
 * @brief  禁用电机
 * @param  motor_id: 电机ID
 */
void Motor_Disable(Motor_ID_t motor_id);

/**
 * @brief  设置电机控制模式（通过ID）
 * @param  motor_id: 电机ID
 * @param  mode: 控制模式
 */
void Motor_SetMode(Motor_ID_t motor_id, Motor_ControlMode_t mode);

/**
 * @brief  设置电机目标值（通过ID）
 * @param  motor_id: 电机ID
 * @param  target: 目标值
 */
void Motor_SetTarget(Motor_ID_t motor_id, float target);

/**
 * @brief  电机更新任务（30kHz，在ADC中断中调用）
 */
void Motor_Update_Task(void);

/**
 * @brief  电机慢速任务（1kHz）
 */
void Motor_SlowTask(void);

/**
 * @brief  电机控制主循环（由HRTIM中断调用）
 */
void Motor_ControlLoop(void);

/**
 * @brief  获取电机状态
 * @param  motor_id: 电机ID (MOTOR_A或MOTOR_B)
 * @retval 电机实例指针
 */
Motor_Instance_t* Motor_GetStatus(Motor_ID_t motor_id);

/**
 * @brief  获取电机状态字符串
 */
const char* Motor_GetStateString(Motor_State_t state);

#endif /* __MOTOR_MANAGER_H */
