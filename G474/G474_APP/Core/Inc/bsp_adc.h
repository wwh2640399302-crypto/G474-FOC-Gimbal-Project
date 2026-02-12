/**
  ******************************************************************************
  * @file           : bsp_adc.h
  * @brief          : ADC驱动 - 三相电流采样和母线电压采样
  * @author         : Copilot
  * @date           : 2026-01-29
  ******************************************************************************
  * 功能说明：
  * 1. ADC1/2/3注入通道同步采样电机ABC三相电流
  * 2. ADC1常规通道采样母线电压
  * 3. 硬件平均滤波和软件一阶低通滤波
  * 4. 电流零点校准
  ******************************************************************************
  */

#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* 配置参数 */
#define ADC_VREF                    2.5f        // 参考电压 2.5V
#define ADC_RESOLUTION              4096.0f     // 12位ADC分辨率
#define CURRENT_SENSE_GAIN          200.0f      // 电流采样增益 (20mΩ × 10)
#define VBUS_SENSE_DIVIDER          6.0f        // 母线电压分压比 1/6

/* 电流滤波器参数 */
#define CURRENT_FILTER_ALPHA        0.3f        // 一阶低通滤波器系数 (0-1)

/* ADC采样数据结构 */
typedef struct {
    // 原始ADC值
    uint16_t adc_raw_ia;
    uint16_t adc_raw_ib;
    uint16_t adc_raw_ic;
    
    // 校准后的电流值 (A)
    float current_ia;
    float current_ib;
    float current_ic;
    
    // 滤波后的电流值 (A)
    float current_ia_filtered;
    float current_ib_filtered;
    float current_ic_filtered;
    
    // 零点校准值
    uint16_t offset_ia;
    uint16_t offset_ib;
    uint16_t offset_ic;
    
    bool calibrated;
} ADC_CurrentData_t;

typedef struct {
    uint16_t adc_raw;           // 原始ADC值
    float voltage;               // 实际电压 (V)
    float voltage_filtered;      // 滤波后电压
} ADC_VbusData_t;

/* 全局变量声明 */
extern ADC_CurrentData_t g_motor_a_current;
extern ADC_CurrentData_t g_motor_b_current;
extern ADC_VbusData_t g_vbus_data;

/* 函数声明 */

/**
 * @brief  ADC初始化
 * @param  None
 * @retval None
 */
void BSP_ADC_Init(void);

/**
 * @brief  启动ADC注入通道采样
 * @param  None
 * @retval None
 */
void BSP_ADC_Start(void);

/**
 * @brief  电流零点校准
 * @param  samples: 校准采样次数
 * @retval true=成功, false=失败
 */
bool BSP_ADC_CalibrateCurrentOffset(uint16_t samples);

/**
 * @brief  获取电机A三相电流
 * @param  ia, ib, ic: 电流指针
 * @retval None
 */
void BSP_ADC_GetMotorA_Current(float *ia, float *ib, float *ic);

/**
 * @brief  获取电机B三相电流
 * @param  ia, ib, ic: 电流指针
 * @retval None
 */
void BSP_ADC_GetMotorB_Current(float *ia, float *ib, float *ic);

/**
 * @brief  获取母线电压
 * @retval 母线电压(V)
 */
float BSP_ADC_GetVbus(void);

/**
 * @brief  ADC转换完成回调（在中断中调用）
 * @param  None
 * @retval None
 */
void BSP_ADC_ConvCpltCallback(void);

/**
 * @brief  ADC注入转换完成回调
 * @param  hadc: ADC句柄
 * @retval None
 */
void BSP_ADC_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc);

/* 内联函数 - ADC值转换为电流 */
static inline float ADC_ToCurrent(uint16_t adc_value, uint16_t offset)
{
    // (ADC - Offset) * Vref / 4096 / Gain = 电流
    float voltage = ((float)adc_value - (float)offset) * ADC_VREF / ADC_RESOLUTION;
    return voltage / CURRENT_SENSE_GAIN;
}

/* 内联函数 - ADC值转换为母线电压 */
static inline float ADC_ToVbus(uint16_t adc_value)
{
    // ADC * Vref / 4096 * 分压比 = 电压
    return ((float)adc_value * ADC_VREF / ADC_RESOLUTION) * VBUS_SENSE_DIVIDER;
}

#endif /* __BSP_ADC_H */
