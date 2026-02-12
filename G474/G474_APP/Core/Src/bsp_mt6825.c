/**
  ******************************************************************************
  * @file           : bsp_mt6825.c
  * @brief          : MT6825磁编码器驱动实现（SPI+DMA）
  ******************************************************************************
  */

#include "bsp_mt6825.h"
#include "spi.h"
#include "gpio.h"
#include <string.h>

/* 私有变量 */
MT6825_Data_t g_encoder_a_data = {0};
MT6825_Data_t g_encoder_b_data = {0};

static uint16_t spi_tx_buffer[2] = {0};
static uint16_t spi_rx_buffer[2] = {0};

/* 私有函数 */
static void MT6825_SelectEncoder(MT6825_ID_t encoder_id, bool select);
static void MT6825_UpdateAngle(MT6825_Data_t *data, uint16_t raw_value);

/**
 * @brief  MT6825初始化
 */
void BSP_MT6825_Init(void)
{
    // 清零数据结构
    memset(&g_encoder_a_data, 0, sizeof(MT6825_Data_t));
    memset(&g_encoder_b_data, 0, sizeof(MT6825_Data_t));
    
    // NSS引脚初始化为高电平（未选中）
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);  // NSS1
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);  // NSS2
    
    HAL_Delay(10);  // 等待编码器稳定
    
    g_encoder_a_data.valid = true;
    g_encoder_b_data.valid = true;
}

/**
 * @brief  启动DMA读取编码器角度
 */
void BSP_MT6825_ReadAngle_DMA(MT6825_ID_t encoder_id)
{
    // 准备发送数据（读取角度寄存器命令）
    spi_tx_buffer[0] = (MT6825_REG_ANGLE << 2) | 0x0000;  // 读命令
    spi_tx_buffer[1] = 0x0000;
    
    // 选中编码器
    MT6825_SelectEncoder(encoder_id, true);
    
    // 启动SPI DMA传输
    HAL_SPI_TransmitReceive_DMA(&hspi1, (uint8_t*)spi_tx_buffer, 
                                (uint8_t*)spi_rx_buffer, 2);
}

/**
 * @brief  阻塞方式读取角度
 */
float BSP_MT6825_ReadAngle(MT6825_ID_t encoder_id)
{
    uint16_t tx_data[2] = {0};
    uint16_t rx_data[2] = {0};
    
    // 准备读取命令
    tx_data[0] = (MT6825_REG_ANGLE << 2);
    tx_data[1] = 0x0000;
    
    // 选中编码器
    MT6825_SelectEncoder(encoder_id, true);
    
    // SPI传输
    HAL_SPI_TransmitReceive(&hspi1, (uint8_t*)tx_data, 
                           (uint8_t*)rx_data, 2, 100);
    
    // 取消选中
    MT6825_SelectEncoder(encoder_id, false);
    
    // 提取14位角度值（假设在第二个字的低14位）
    uint16_t raw_angle = rx_data[1] & 0x3FFF;
    
    // 更新数据
    MT6825_Data_t *data = (encoder_id == MT6825_ENCODER_A) ? 
                          &g_encoder_a_data : &g_encoder_b_data;
    MT6825_UpdateAngle(data, raw_angle);
    
    return data->angle_rad;
}

/**
 * @brief  获取编码器数据
 */
MT6825_Data_t* BSP_MT6825_GetData(MT6825_ID_t encoder_id)
{
    return (encoder_id == MT6825_ENCODER_A) ? 
           &g_encoder_a_data : &g_encoder_b_data;
}

/**
 * @brief  计算转速
 */
void BSP_MT6825_CalculateSpeed(MT6825_ID_t encoder_id)
{
    MT6825_Data_t *data = (encoder_id == MT6825_ENCODER_A) ? 
                          &g_encoder_a_data : &g_encoder_b_data;
    
    static uint16_t prev_angle_a = 0;
    static uint16_t prev_angle_b = 0;
    static uint32_t prev_time_a = 0;
    static uint32_t prev_time_b = 0;
    
    uint32_t current_time = HAL_GetTick();
    uint16_t *prev_angle = (encoder_id == MT6825_ENCODER_A) ? 
                           &prev_angle_a : &prev_angle_b;
    uint32_t *prev_time = (encoder_id == MT6825_ENCODER_A) ? 
                          &prev_time_a : &prev_time_b;
    
    if (*prev_time > 0)
    {
        uint32_t dt = current_time - *prev_time;
        if (dt > 0)
        {
            // 计算角度变化（处理溢出）
            int32_t angle_diff = (int32_t)data->raw_angle - (int32_t)(*prev_angle);
            
            // 处理跨越0点的情况
            if (angle_diff > (MT6825_RESOLUTION / 2))
                angle_diff -= MT6825_RESOLUTION;
            else if (angle_diff < -(MT6825_RESOLUTION / 2))
                angle_diff += MT6825_RESOLUTION;
            
            // 计算角速度（rad/s）
            float d_angle = (float)angle_diff * MT6825_ANGLE_TO_RAD;
            float dt_sec = (float)dt / 1000.0f;
            data->speed_rads = d_angle / dt_sec;
            
            // 转换为RPM
            data->speed_rpm = data->speed_rads * 60.0f / (2.0f * 3.14159265359f);
        }
    }
    
    *prev_angle = data->raw_angle;
    *prev_time = current_time;
}

/**
 * @brief  选中/取消选中编码器
 */
static void MT6825_SelectEncoder(MT6825_ID_t encoder_id, bool select)
{
    GPIO_TypeDef *port = GPIOA;
    uint16_t pin = (encoder_id == MT6825_ENCODER_A) ? GPIO_PIN_3 : GPIO_PIN_4;
    
    // 低电平选中，高电平取消
    HAL_GPIO_WritePin(port, pin, select ? GPIO_PIN_RESET : GPIO_PIN_SET);
    
    if (select) {
        // 等待稳定
        for (volatile int i = 0; i < 10; i++);
    }
}

/**
 * @brief  更新角度数据
 */
static void MT6825_UpdateAngle(MT6825_Data_t *data, uint16_t raw_value)
{
    data->raw_angle = raw_value & 0x3FFF;  // 14位有效
    data->angle_rad = (float)data->raw_angle * MT6825_ANGLE_TO_RAD;
    data->angle_deg = data->angle_rad * 180.0f / 3.14159265359f;
    data->last_update_time = HAL_GetTick();
}

/**
 * @brief  SPI DMA传输完成回调
 */
void BSP_MT6825_SPI_RxCpltCallback(void)
{
    // 取消选中编码器（需要知道是哪个编码器，这里简化处理）
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    
    // 提取角度值
    uint16_t raw_angle = spi_rx_buffer[1] & 0x3FFF;
    
    // 更新数据（这里需要根据实际情况判断是哪个编码器）
    // 简化处理：假设固定顺序读取
    static uint8_t read_seq = 0;
    if (read_seq == 0) {
        MT6825_UpdateAngle(&g_encoder_a_data, raw_angle);
        read_seq = 1;
    } else {
        MT6825_UpdateAngle(&g_encoder_b_data, raw_angle);
        read_seq = 0;
    }
}

/* HAL库回调函数重定向 */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi == &hspi1) {
        BSP_MT6825_SPI_RxCpltCallback();
    }
}
