/**
  ******************************************************************************
  * @file           : bsp_hrtim.c
  * @brief          : HRTIM驱动实现 - SVPWM调制
  ******************************************************************************
  * HRTIM通道映射（按照用户需求）：
  * 电机A: HRTIM_B (U相), HRTIM_A (V相), HRTIM_E (W相)
  *   - TB2/TB1 (高端/低端) - U相
  *   - TA2/TA1 (高端/低端) - V相  
  *   - TE2/TE1 (高端/低端) - W相
  *   - FLT1: 硬件故障中断
  * 
  * 电机B: HRTIM_F (U相), HRTIM_D (V相), HRTIM_C (W相)
  *   - TF2/TF1 (高端/低端) - U相
  *   - TD2/TD1 (高端/低端) - V相
  *   - TC2/TC1 (高端/低端) - W相
  *   - FLT4: 硬件故障中断
  ******************************************************************************
  */

#include "bsp_hrtim.h"
#include "hrtim.h"
#include <math.h>

/* 常量定义 */
#define SQRT3               1.732050808f
#define ONE_DIV_SQRT3       0.577350269f
#define TWO_DIV_3           0.666666667f
#define ONE_DIV_3           0.333333333f

/* 私有变量 */
static bool motor_a_enabled = false;
static bool motor_b_enabled = false;

/* 私有函数 */
static void HRTIM_SetCompare(uint32_t timer, uint32_t compare1, uint32_t compare2);
static uint32_t HRTIM_DutyToCmp(float duty);

/**
 * @brief  HRTIM初始化
 */
void BSP_HRTIM_Init(void)
{
    // 配置已由CubeMX生成，这里做额外配置
    motor_a_enabled = false;
    motor_b_enabled = false;
}

/**
 * @brief  启动HRTIM PWM输出
 */
void BSP_HRTIM_Start(void)
{
    // 启动HRTIM主定时器
    HAL_HRTIM_WaveformCountStart(&hhrtim1, HRTIM_TIMERID_MASTER);
    
    // 启动所有定时器的PWM输出
    // 电机A: TB(U相), TA(V相), TE(W相)
    // 电机B: TF(U相), TD(V相), TC(W相)
    HAL_HRTIM_WaveformOutputStart(&hhrtim1, 
        HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2 |  // Motor A - U相
        HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2 |  // Motor A - V相
        HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2 |  // Motor A - W相
        HRTIM_OUTPUT_TF1 | HRTIM_OUTPUT_TF2 |  // Motor B - U相
        HRTIM_OUTPUT_TD1 | HRTIM_OUTPUT_TD2 |  // Motor B - V相
        HRTIM_OUTPUT_TC1 | HRTIM_OUTPUT_TC2);  // Motor B - W相
}

/**
 * @brief  停止HRTIM PWM输出
 */
void BSP_HRTIM_Stop(void)
{
    HAL_HRTIM_WaveformOutputStop(&hhrtim1, 
        HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2 |
        HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2 |
        HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2 |
        HRTIM_OUTPUT_TC1 | HRTIM_OUTPUT_TC2 |
        HRTIM_OUTPUT_TD1 | HRTIM_OUTPUT_TD2 |
        HRTIM_OUTPUT_TF1 | HRTIM_OUTPUT_TF2);
    
    HAL_HRTIM_WaveformCountStop(&hhrtim1, HRTIM_TIMERID_MASTER);
}

/**
 * @brief  SVPWM调制算法
 */
void BSP_HRTIM_SVPWM(float v_alpha, float v_beta, float v_bus, SVPWM_Output_t *output)
{
    float u_alpha, u_beta;
    float u1, u2, u3;
    float t1, t2, t0;
    float ta, tb, tc;
    uint8_t sector;
    
    // 归一化电压
    u_alpha = v_alpha / v_bus;
    u_beta = v_beta / v_bus;
    
    // 计算参考电压在三个坐标轴上的投影
    u1 = u_beta;
    u2 = -0.5f * u_beta + SQRT3 * 0.5f * u_alpha;
    u3 = -0.5f * u_beta - SQRT3 * 0.5f * u_alpha;
    
    // 判断扇区
    if (u1 > 0.0f)
    {
        if (u2 > 0.0f)
            sector = 1;  // Sector 1
        else if (u3 > 0.0f)
            sector = 6;  // Sector 6
        else
            sector = 5;  // Sector 5
    }
    else
    {
        if (u2 > 0.0f)
            sector = 2;  // Sector 2
        else if (u3 > 0.0f)
            sector = 3;  // Sector 3
        else
            sector = 4;  // Sector 4
    }
    
    output->sector = sector;
    
    // 计算矢量作用时间
    switch (sector)
    {
        case 1:
            t1 = u2;
            t2 = u1;
            break;
        case 2:
            t1 = -u3;
            t2 = -u2;
            break;
        case 3:
            t1 = u1;
            t2 = u3;
            break;
        case 4:
            t1 = -u2;
            t2 = -u1;
            break;
        case 5:
            t1 = u3;
            t2 = u2;
            break;
        case 6:
            t1 = -u1;
            t2 = -u3;
            break;
        default:
            t1 = 0.0f;
            t2 = 0.0f;
            break;
    }
    
    // 限制调制深度
    float t_sum = t1 + t2;
    if (t_sum > SVPWM_MAX_MODULATION)
    {
        float scale = SVPWM_MAX_MODULATION / t_sum;
        t1 *= scale;
        t2 *= scale;
    }
    
    // 零矢量时间
    t0 = 1.0f - t1 - t2;
    
    // 七段式SVPWM
    switch (sector)
    {
        case 1:
            ta = t1 + t2 + t0 * 0.5f;
            tb = t2 + t0 * 0.5f;
            tc = t0 * 0.5f;
            break;
        case 2:
            ta = t1 + t0 * 0.5f;
            tb = t1 + t2 + t0 * 0.5f;
            tc = t0 * 0.5f;
            break;
        case 3:
            ta = t0 * 0.5f;
            tb = t1 + t2 + t0 * 0.5f;
            tc = t2 + t0 * 0.5f;
            break;
        case 4:
            ta = t0 * 0.5f;
            tb = t1 + t0 * 0.5f;
            tc = t1 + t2 + t0 * 0.5f;
            break;
        case 5:
            ta = t2 + t0 * 0.5f;
            tb = t0 * 0.5f;
            tc = t1 + t2 + t0 * 0.5f;
            break;
        case 6:
            ta = t1 + t2 + t0 * 0.5f;
            tb = t0 * 0.5f;
            tc = t1 + t0 * 0.5f;
            break;
        default:
            ta = tb = tc = 0.5f;
            break;
    }
    
    // 限制占空比范围
    output->duty_a = fmaxf(SVPWM_MIN_DUTY, fminf(SVPWM_MAX_DUTY, ta));
    output->duty_b = fmaxf(SVPWM_MIN_DUTY, fminf(SVPWM_MAX_DUTY, tb));
    output->duty_c = fmaxf(SVPWM_MIN_DUTY, fminf(SVPWM_MAX_DUTY, tc));
}

/**
 * @brief  设置电机A三相PWM占空比
 */
void BSP_HRTIM_SetMotorA_PWM(float duty_a, float duty_b, float duty_c)
{
    if (!motor_a_enabled) return;
    
    uint32_t cmp_a = HRTIM_DutyToCmp(duty_a);
    uint32_t cmp_b = HRTIM_DutyToCmp(duty_b);
    uint32_t cmp_c = HRTIM_DutyToCmp(duty_c);
    
    // TimerA - Phase A
    HRTIM_SetCompare(HRTIM_TIMERINDEX_TIMER_A, cmp_a, cmp_a);
    // TimerB - Phase B
    HRTIM_SetCompare(HRTIM_TIMERINDEX_TIMER_B, cmp_b, cmp_b);
    // TimerE - Phase C
    HRTIM_SetCompare(HRTIM_TIMERINDEX_TIMER_E, cmp_c, cmp_c);
}

/**
 * @brief  设置电机B三相PWM占空比
 */
void BSP_HRTIM_SetMotorB_PWM(float duty_a, float duty_b, float duty_c)
{
    if (!motor_b_enabled) return;
    
    uint32_t cmp_a = HRTIM_DutyToCmp(duty_a);
    uint32_t cmp_b = HRTIM_DutyToCmp(duty_b);
    uint32_t cmp_c = HRTIM_DutyToCmp(duty_c);
    
    // TimerC - Phase A
    HRTIM_SetCompare(HRTIM_TIMERINDEX_TIMER_C, cmp_a, cmp_a);
    // TimerD - Phase B
    HRTIM_SetCompare(HRTIM_TIMERINDEX_TIMER_D, cmp_b, cmp_b);
    // TimerF - Phase C
    HRTIM_SetCompare(HRTIM_TIMERINDEX_TIMER_F, cmp_c, cmp_c);
}

/**
 * @brief  紧急停止电机PWM
 */
void BSP_HRTIM_EmergencyStop(Motor_ID_t motor_id)
{
    if (motor_id == MOTOR_A)
    {
        BSP_HRTIM_SetMotorA_PWM(0.0f, 0.0f, 0.0f);
        motor_a_enabled = false;
    }
    else
    {
        BSP_HRTIM_SetMotorB_PWM(0.0f, 0.0f, 0.0f);
        motor_b_enabled = false;
    }
}

/**
 * @brief  使能/禁用电机PWM输出
 */
void BSP_HRTIM_Enable(Motor_ID_t motor_id, bool enable)
{
    if (motor_id == MOTOR_A)
    {
        motor_a_enabled = enable;
        if (!enable) {
            BSP_HRTIM_SetMotorA_PWM(0.0f, 0.0f, 0.0f);
        }
    }
    else
    {
        motor_b_enabled = enable;
        if (!enable) {
            BSP_HRTIM_SetMotorB_PWM(0.0f, 0.0f, 0.0f);
        }
    }
}

/**
 * @brief  设置HRTIM比较值
 */
static void HRTIM_SetCompare(uint32_t timer, uint32_t compare1, uint32_t compare2)
{
    __HAL_HRTIM_SETCOMPARE(&hhrtim1, timer, HRTIM_COMPAREUNIT_1, compare1);
    __HAL_HRTIM_SETCOMPARE(&hhrtim1, timer, HRTIM_COMPAREUNIT_2, compare2);
}

/**
 * @brief  占空比转换为比较值
 */
static uint32_t HRTIM_DutyToCmp(float duty)
{
    return (uint32_t)(duty * (float)HRTIM_PERIOD);
}

/**
 * @brief  HRTIM故障中断回调
 */
void BSP_HRTIM_FaultCallback(void)
{
    // 故障发生，紧急停止所有PWM
    BSP_HRTIM_EmergencyStop(MOTOR_A);
    BSP_HRTIM_EmergencyStop(MOTOR_B);
    
    // 可以在这里添加故障处理逻辑
    // 例如：设置故障标志，触发LED指示等
}

/* HAL库回调函数重定向 */
void HAL_HRTIM_FaultCallback(HRTIM_HandleTypeDef *hhrtim, uint32_t FaultSource)
{
    BSP_HRTIM_FaultCallback();
}
