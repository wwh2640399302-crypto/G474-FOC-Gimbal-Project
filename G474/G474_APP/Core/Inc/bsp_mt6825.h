/**
  ******************************************************************************
  * @file           : bsp_mt6825.h
  * @brief          : MT6825磁编码器驱动（SPI+DMA）
  ******************************************************************************
  */

#ifndef __BSP_MT6825_H
#define __BSP_MT6825_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* MT6825寄存器地址 */
#define MT6825_REG_ANGLE        0x0003  // 角度寄存器

/* MT6825配置 */
#define MT6825_RESOLUTION       16384   // 14位分辨率
#define MT6825_ANGLE_TO_RAD     (2.0f * 3.14159265359f / 16384.0f)

/* 编码器数据结构 */
typedef struct {
    uint16_t raw_angle;         // 原始角度值 (0-16383)
    float angle_rad;            // 角度（弧度）
    float angle_deg;            // 角度（度）
    float speed_rpm;            // 转速（RPM）
    float speed_rads;           // 角速度（rad/s）
    uint32_t last_update_time;  // 上次更新时间
    bool valid;                 // 数据有效标志
} MT6825_Data_t;

typedef enum {
    MT6825_ENCODER_A = 0,  // SPI1_NSS1
    MT6825_ENCODER_B = 1   // SPI1_NSS2
} MT6825_ID_t;

/* 全局变量 */
extern MT6825_Data_t g_encoder_a_data;
extern MT6825_Data_t g_encoder_b_data;

/* 函数声明 */

/**
 * @brief  MT6825初始化
 */
void BSP_MT6825_Init(void);

/**
 * @brief  启动DMA读取编码器
 * @param  encoder_id: 编码器ID
 */
void BSP_MT6825_ReadAngle_DMA(MT6825_ID_t encoder_id);

/**
 * @brief  阻塞方式读取角度
 * @param  encoder_id: 编码器ID
 * @retval 角度值（弧度）
 */
float BSP_MT6825_ReadAngle(MT6825_ID_t encoder_id);

/**
 * @brief  获取编码器数据
 * @param  encoder_id: 编码器ID
 * @retval 编码器数据指针
 */
MT6825_Data_t* BSP_MT6825_GetData(MT6825_ID_t encoder_id);

/**
 * @brief  计算转速
 * @param  encoder_id: 编码器ID
 */
void BSP_MT6825_CalculateSpeed(MT6825_ID_t encoder_id);

#endif /* __BSP_MT6825_H */
