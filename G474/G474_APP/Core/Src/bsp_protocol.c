/**
 ******************************************************************************
 * @file    bsp_protocol.c
 * @brief   UART通信协议实现
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 */

#include "bsp_protocol.h"
#include "usart.h"
#include <string.h>

/* ======================== 内部变量 ======================== */

static Protocol_CB_t s_protocol;
static uint8_t s_uart_rx_byte;  // 单字节接收缓冲

/* ======================== CRC16计算 ======================== */

/**
 * @brief 计算CRC16 (CCITT)
 */
static uint16_t CRC16_Calculate(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    uint16_t i, j;
    
    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    
    return crc;
}

/* ======================== 初始化函数 ======================== */

void BSP_Protocol_Init(UART_HandleTypeDef *huart)
{
    memset(&s_protocol, 0, sizeof(Protocol_CB_t));
    
    s_protocol.huart = huart;
    s_protocol.rx_state = RX_STATE_IDLE;
    s_protocol.tx_seq = 0;
    
    // 启动单字节接收中断
    HAL_UART_Receive_IT(huart, &s_uart_rx_byte, 1);
}

/* ======================== 接收处理 ======================== */

void BSP_Protocol_RxCallback(void)
{
    uint8_t byte = s_uart_rx_byte;
    
    switch (s_protocol.rx_state) {
        case RX_STATE_IDLE:
            if (byte == PROTOCOL_HEAD) {
                s_protocol.rx_frame.head = byte;
                s_protocol.rx_state = RX_STATE_LEN;
                s_protocol.rx_index = 0;
            }
            break;
            
        case RX_STATE_LEN:
            if (byte <= PROTOCOL_MAX_DATA_LEN) {
                s_protocol.rx_frame.len = byte;
                s_protocol.rx_buf[s_protocol.rx_index++] = byte;
                s_protocol.rx_state = RX_STATE_CMD;
            } else {
                s_protocol.rx_state = RX_STATE_IDLE;
                s_protocol.rx_error_cnt++;
            }
            break;
            
        case RX_STATE_CMD:
            s_protocol.rx_frame.cmd = byte;
            s_protocol.rx_buf[s_protocol.rx_index++] = byte;
            s_protocol.rx_state = RX_STATE_SEQ;
            break;
            
        case RX_STATE_SEQ:
            s_protocol.rx_frame.seq = byte;
            s_protocol.rx_buf[s_protocol.rx_index++] = byte;
            s_protocol.rx_data_cnt = 0;
            
            if (s_protocol.rx_frame.len == 0) {
                s_protocol.rx_state = RX_STATE_CRC_H;
            } else {
                s_protocol.rx_state = RX_STATE_DATA;
            }
            break;
            
        case RX_STATE_DATA:
            s_protocol.rx_frame.data[s_protocol.rx_data_cnt++] = byte;
            s_protocol.rx_buf[s_protocol.rx_index++] = byte;
            
            if (s_protocol.rx_data_cnt >= s_protocol.rx_frame.len) {
                s_protocol.rx_state = RX_STATE_CRC_H;
            }
            break;
            
        case RX_STATE_CRC_H:
            s_protocol.rx_frame.crc = byte << 8;
            s_protocol.rx_state = RX_STATE_CRC_L;
            break;
            
        case RX_STATE_CRC_L:
            s_protocol.rx_frame.crc |= byte;
            s_protocol.rx_state = RX_STATE_END;
            break;
            
        case RX_STATE_END:
            s_protocol.rx_state = RX_STATE_IDLE;
            
            if (byte == PROTOCOL_END) {
                // 校验CRC
                uint16_t calc_crc = CRC16_Calculate(s_protocol.rx_buf, s_protocol.rx_index);
                
                if (calc_crc == s_protocol.rx_frame.crc) {
                    // CRC正确，处理命令
                    s_protocol.rx_frame_cnt++;
                    BSP_Protocol_CmdCallback(&s_protocol.rx_frame);
                } else {
                    // CRC错误
                    s_protocol.crc_error_cnt++;
                    BSP_Protocol_SendAck(CMD_ACK_CRC_ERROR, s_protocol.rx_frame.seq, NULL, 0);
                }
            } else {
                s_protocol.rx_error_cnt++;
            }
            break;
            
        default:
            s_protocol.rx_state = RX_STATE_IDLE;
            break;
    }
    
    // 继续接收下一个字节
    HAL_UART_Receive_IT(s_protocol.huart, &s_uart_rx_byte, 1);
}

/* ======================== 发送函数 ======================== */

bool BSP_Protocol_SendFrame(uint8_t cmd, const uint8_t *data, uint8_t len)
{
    if (s_protocol.tx_busy || len > PROTOCOL_MAX_DATA_LEN) {
        return false;
    }
    
    uint16_t index = 0;
    uint16_t crc;
    
    // 构建帧
    s_protocol.tx_buf[index++] = PROTOCOL_HEAD;
    s_protocol.tx_buf[index++] = len;
    s_protocol.tx_buf[index++] = cmd;
    s_protocol.tx_buf[index++] = s_protocol.tx_seq++;
    
    // 复制数据
    if (len > 0 && data != NULL) {
        memcpy(&s_protocol.tx_buf[index], data, len);
        index += len;
    }
    
    // 计算CRC (从LEN到DATA结束)
    crc = CRC16_Calculate(&s_protocol.tx_buf[1], index - 1);
    s_protocol.tx_buf[index++] = crc >> 8;
    s_protocol.tx_buf[index++] = crc & 0xFF;
    
    // 帧尾
    s_protocol.tx_buf[index++] = PROTOCOL_END;
    
    // 发送
    s_protocol.tx_busy = true;
    HAL_StatusTypeDef status = HAL_UART_Transmit_IT(s_protocol.huart, s_protocol.tx_buf, index);
    
    if (status == HAL_OK) {
        s_protocol.tx_frame_cnt++;
        return true;
    } else {
        s_protocol.tx_busy = false;
        return false;
    }
}

bool BSP_Protocol_SendAck(uint8_t cmd, uint8_t seq, const uint8_t *data, uint8_t len)
{
    if (s_protocol.tx_busy || len > PROTOCOL_MAX_DATA_LEN) {
        return false;
    }
    
    uint16_t index = 0;
    uint16_t crc;
    
    // 构建帧
    s_protocol.tx_buf[index++] = PROTOCOL_HEAD;
    s_protocol.tx_buf[index++] = len;
    s_protocol.tx_buf[index++] = cmd;
    s_protocol.tx_buf[index++] = seq;  // 使用请求帧的序列号
    
    // 复制数据
    if (len > 0 && data != NULL) {
        memcpy(&s_protocol.tx_buf[index], data, len);
        index += len;
    }
    
    // 计算CRC
    crc = CRC16_Calculate(&s_protocol.tx_buf[1], index - 1);
    s_protocol.tx_buf[index++] = crc >> 8;
    s_protocol.tx_buf[index++] = crc & 0xFF;
    
    // 帧尾
    s_protocol.tx_buf[index++] = PROTOCOL_END;
    
    // 发送
    s_protocol.tx_busy = true;
    HAL_StatusTypeDef status = HAL_UART_Transmit_IT(s_protocol.huart, s_protocol.tx_buf, index);
    
    if (status == HAL_OK) {
        s_protocol.tx_frame_cnt++;
        return true;
    } else {
        s_protocol.tx_busy = false;
        return false;
    }
}

/* ======================== 周期处理 ======================== */

void BSP_Protocol_Process(void)
{
    // 检查发送是否完成
    if (s_protocol.tx_busy) {
        if (__HAL_UART_GET_FLAG(s_protocol.huart, UART_FLAG_TC)) {
            s_protocol.tx_busy = false;
        }
    }
    
    // 这里可以添加超时检测、心跳包等功能
}

/* ======================== 统计信息 ======================== */

void BSP_Protocol_GetStats(uint32_t *rx_cnt, uint32_t *tx_cnt, uint32_t *err_cnt)
{
    if (rx_cnt) *rx_cnt = s_protocol.rx_frame_cnt;
    if (tx_cnt) *tx_cnt = s_protocol.tx_frame_cnt;
    if (err_cnt) *err_cnt = s_protocol.rx_error_cnt + s_protocol.crc_error_cnt;
}

/* ======================== 命令处理回调 (弱定义) ======================== */

/**
 * @brief 命令处理回调 (用户可以在app_main.c中重新实现)
 */
__weak void BSP_Protocol_CmdCallback(Protocol_Frame_t *frame)
{
    // 默认实现：发送"无效命令"应答
    BSP_Protocol_SendAck(CMD_ACK_INVALID_CMD, frame->seq, NULL, 0);
}

/* ======================== HAL UART发送完成回调 ======================== */

/**
 * @brief UART发送完成回调 (在stm32g4xx_it.c中被调用)
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == s_protocol.huart) {
        s_protocol.tx_busy = false;
    }
}
