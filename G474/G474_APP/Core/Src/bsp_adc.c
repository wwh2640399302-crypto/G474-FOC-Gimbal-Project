/**
  ******************************************************************************
  * @file           : bsp_adc.c
  * @brief          : ADC驱动实现（修正版）
  * @note           : 采样顺序：Vbus → 电机A三相 → 电机B三相
  ******************************************************************************
  * ADC通道映射：
  * 电机A: ADC2_IN12(Ia), ADC3_IN1(Ib), ADC1_IN6(Ic) - 同步采样
  * 电机B: ADC2_IN9(Ia), ADC1_IN1(Ib), ADC3_IN12(Ic) - 同步采样
  * Vbus: ADC1_IN2 - 单通道DMA
  * 
  * 电流采样增益: 20mΩ × 10 = 0.2Ω
  * Vbus分压: 1/6
  * Vref: 2.5V
  ******************************************************************************
  */

#include "bsp_adc.h"
#include "adc.h"
#include <string.h>
#include <math.h>

/* 全局变量定义 */
ADC_CurrentData_t g_motor_a_current = {0};
ADC_CurrentData_t g_motor_b_current = {0};
ADC_VbusData_t g_vbus_data = {0};

/* 私有函数 */
static void ADC_ApplyCurrentFilter(ADC_CurrentData_t *data);
static inline float ADC_ToCurrent(uint16_t adc_raw, uint16_t offset);
static inline float ADC_ToVbus(uint16_t adc_raw);

/**
 * @brief  ADC初始化
 */
void BSP_ADC_Init(void)
{
    // 清零数据
    memset(&g_motor_a_current, 0, sizeof(ADC_CurrentData_t));
    memset(&g_motor_b_current, 0, sizeof(ADC_CurrentData_t));
    memset(&g_vbus_data, 0, sizeof(ADC_VbusData_t));
    
    // ADC校准
    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
    HAL_ADCEx_Calibration_Start(&hadc3, ADC_SINGLE_ENDED);
}

/**
 * @brief  启动ADC采样
 */
void BSP_ADC_Start(void)
{
    // 启动常规通道DMA采样（Vbus - ADC1_IN2）
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)&g_vbus_data.adc_raw, 1);
    
    // 启动注入通道中断采样（电流采样，由HRTIM触发）
    HAL_ADCEx_InjectedStart_IT(&hadc1);
    HAL_ADCEx_InjectedStart_IT(&hadc2);
    HAL_ADCEx_InjectedStart_IT(&hadc3);
}

/**
 * @brief  电流零点校准
 */
bool BSP_ADC_CalibrateCurrentOffset(uint16_t samples)
{
    if (samples == 0) return false;
    
    uint32_t sum_a_ia = 0, sum_a_ib = 0, sum_a_ic = 0;
    uint32_t sum_b_ia = 0, sum_b_ib = 0, sum_b_ic = 0;
    
    for (uint16_t i = 0; i < samples; i++)
    {
        // 等待ADC转换（假设HRTIM已经在运行）
        HAL_Delay(1);
        
        // 累加ADC值
        sum_a_ia += g_motor_a_current.adc_raw_ia;
        sum_a_ib += g_motor_a_current.adc_raw_ib;
        sum_a_ic += g_motor_a_current.adc_raw_ic;
        
        sum_b_ia += g_motor_b_current.adc_raw_ia;
        sum_b_ib += g_motor_b_current.adc_raw_ib;
        sum_b_ic += g_motor_b_current.adc_raw_ic;
    }
    
    // 计算平均值作为零点
    g_motor_a_current.offset_ia = sum_a_ia / samples;
    g_motor_a_current.offset_ib = sum_a_ib / samples;
    g_motor_a_current.offset_ic = sum_a_ic / samples;
    
    g_motor_b_current.offset_ia = sum_b_ia / samples;
    g_motor_b_current.offset_ib = sum_b_ib / samples;
    g_motor_b_current.offset_ic = sum_b_ic / samples;
    
    g_motor_a_current.calibrated = true;
    g_motor_b_current.calibrated = true;
    
    return true;
}

/**
 * @brief  获取电机A三相电流
 */
void BSP_ADC_GetMotorA_Current(float *ia, float *ib, float *ic)
{
    *ia = g_motor_a_current.current_ia_filtered;
    *ib = g_motor_a_current.current_ib_filtered;
    *ic = g_motor_a_current.current_ic_filtered;
}

/**
 * @brief  获取电机B三相电流
 */
void BSP_ADC_GetMotorB_Current(float *ia, float *ib, float *ic)
{
    *ia = g_motor_b_current.current_ia_filtered;
    *ib = g_motor_b_current.current_ib_filtered;
    *ic = g_motor_b_current.current_ic_filtered;
}

/**
 * @brief  获取母线电压
 */
float BSP_ADC_GetVbus(void)
{
    return g_vbus_data.voltage_filtered;
}

/**每个30kHz周期会触发两次：
 *         第一次：电机A (ADC1/2/3同步采样)
 *         第二次：电机B (ADC1/2/3同步采样)
 */
void BSP_ADC_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    // 使用静态变量区分电机A/B采样
    static uint8_t sample_phase = 0;  // 0=电机A, 1=电机B
    
    if (hadc == &hadc3)  // ADC3作为同步采样完成标志
    {
        if (sample_phase == 0)
        {
            // ========== 电机A三相数据读取 ==========
            g_motor_a_current.adc_raw_ia = HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_1);  // ADC2_IN12
            g_motor_a_current.adc_raw_ib = HAL_ADCEx_InjectedGetValue(&hadc3, ADC_INJECTED_RANK_1);  // ADC3_IN1
            g_motor_a_current.adc_raw_ic = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);  // ADC1_IN6
            
            // 转换为实际电流值
            if (g_motor_a_current.calibrated)
            {
                g_motor_a_current.current_ia = ADC_ToCurrent(g_motor_a_current.adc_raw_ia, 
                                                              g_motor_a_current.offset_ia);
                g_motor_a_current.current_ib = ADC_ToCurrent(g_motor_a_current.adc_raw_ib, 
                                                              g_motor_a_current.offset_ib);
                g_motor_a_current.current_ic = ADC_ToCurrent(g_motor_a_current.adc_raw_ic, 
                                                              g_motor_a_current.offset_ic);
                ADC_ApplyCurrentFilter(&g_motor_a_current);
            }
            
            sample_phase = 1;  // 下次采样电机B
        }
        else
        {
            // ========== 电机B三相数据读取 ==========
            g_motor_b_current.adc_raw_ia = HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_1);  // ADC2_IN9
            g_motor_b_current.adc_raw_ib = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);  // ADC1_IN1
            g_motor_b_current.adc_raw_ic = HAL_ADCEx_InjectedGetValue(&hadc3, ADC_INJECTED_RANK_1);  // ADC3_IN12
            
            // 转换为实际电流值
            if (g_motor_b_current.calibrated)
            {
                g_motor_b_current.current_ia = ADC_ToCurrent(g_motor_b_current.adc_raw_ia, 
                                                              g_motor_b_current.offset_ia);
                g_motor_b_current.current_ib = ADC_ToCurrent(g_motor_b_current.adc_raw_ib, 
                                                              g_motor_b_current.offset_ib);
                g_motor_b_current.current_ic = ADC_ToCurrent(g_motor_b_current.adc_raw_ic, 
                                                              g_motor_b_current.offset_ic);
                ADC_ApplyCurrentFilter(&g_motor_b_current);
            }
            
            sample_phase = 0;  // 下次采样电机A
        }
    }
}

/**
 * @brief  ADC DMA转换完成回调（母线电压）
 */
void BSP_ADC_ConvCpltCallback(void)
{
    // 转换母线电压
    g_vbus_data.voltage = ADC_ToVbus(g_vbus_data.adc_raw);
    
    // 一阶低通滤波
    g_vbus_data.voltage_filtered = g_vbus_data.voltage_filtered * (1.0f - CURRENT_FILTER_ALPHA) 
                                   + g_vbus_data.voltage * CURRENT_FILTER_ALPHA;
}

/**
 * @brief  应用电流滤波器
 */
static void ADC_ApplyCurrentFilter(ADC_CurrentData_t *data)
{
    // 一阶低通滤波
    data->current_ia_filtered = data->current_ia_filtered * (1.0f - CURRENT_FILTER_ALPHA) 
                               + data->current_ia * CURRENT_FILTER_ALPHA;
    data->current_ib_filtered = data->current_ib_filtered * (1.0f - CURRENT_FILTER_ALPHA) 
                               + data->current_ib * CURRENT_FILTER_ALPHA;
    data->current_ic_filtered = data->current_ic_filtered * (1.0f - CURRENT_FILTER_ALPHA) 
                               + data->current_ic * CURRENT_FILTER_ALPHA;
}

/**
 * @brief  ADC原始值转换为电流值
 * @param  adc_raw: ADC原始值 (0-4095)
 * @param  offset: 零点偏移量
 * @retval 电流值 (A)
 * 
 * 转换函数已在bsp_adc.h中定义为内联函数
 */

/* HAL库回调函数重定向 */
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    BSP_ADC_InjectedConvCpltCallback(hadc);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc == &hadc1) {
        BSP_ADC_ConvCpltCallback();
    }
}
