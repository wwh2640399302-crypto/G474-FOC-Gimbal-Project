/**
 ******************************************************************************
 * @file    bsp_protocol.h
 * @brief   UART通信协议头文件
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 * 
 * 通信协议说明:
 * 
 * 帧格式 (最小10字节):
 *   +------+------+------+------+--------+-----+-----+
 *   | HEAD | LEN  | CMD  | SEQ  | DATA   | CRC | END |
 *   | 0xAA | 1B   | 1B   | 1B   | 0-128B | 2B  | 0x55|
 *   +------+------+------+------+--------+-----+-----+
 * 
 * - HEAD: 帧头 0xAA
 * - LEN:  数据长度 (0-128)
 * - CMD:  命令码
 * - SEQ:  序列号 (用于应答匹配)
 * - DATA: 数据负载
 * - CRC:  CRC16校验 (从LEN到DATA结束)
 * - END:  帧尾 0x55
 * 
 * 命令码定义:
 *   0x01-0x1F: 读取命令
 *   0x20-0x3F: 写入命令
 *   0x40-0x5F: 控制命令
 *   0x60-0x7F: 流式数据
 *   0x80-0xFF: 应答/错误
 * 
 ******************************************************************************
 */

#ifndef __BSP_PROTOCOL_H
#define __BSP_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* ======================== 协议配置 ======================== */

#define PROTOCOL_HEAD           0xAA    // 帧头
#define PROTOCOL_END            0x55    // 帧尾
#define PROTOCOL_MAX_DATA_LEN   128     // 最大数据长度
#define PROTOCOL_RX_BUF_SIZE    256     // 接收缓冲区大小
#define PROTOCOL_TX_BUF_SIZE    256     // 发送缓冲区大小

/* ======================== 命令码定义 ======================== */

// 读取命令 (0x01-0x1F)
#define CMD_READ_STATUS         0x01    // 读取系统状态
#define CMD_READ_MOTOR_A        0x02    // 读取电机A状态
#define CMD_READ_MOTOR_B        0x03    // 读取电机B状态
#define CMD_READ_ADC            0x04    // 读取ADC原始值
#define CMD_READ_ENCODER_A      0x05    // 读取编码器A
#define CMD_READ_ENCODER_B      0x06    // 读取编码器B
#define CMD_READ_PARAMS         0x07    // 读取参数

// 写入命令 (0x20-0x3F)
#define CMD_WRITE_TARGET_A      0x20    // 设置电机A目标值
#define CMD_WRITE_TARGET_B      0x21    // 设置电机B目标值
#define CMD_WRITE_PID_CURRENT   0x22    // 设置电流环PID
#define CMD_WRITE_PID_SPEED     0x23    // 设置速度环PID
#define CMD_WRITE_PID_POSITION  0x24    // 设置位置环PID
#define CMD_WRITE_LIMIT         0x25    // 设置限制值

// 控制命令 (0x40-0x5F)
#define CMD_CTRL_ENABLE_A       0x40    // 使能电机A
#define CMD_CTRL_DISABLE_A      0x41    // 失能电机A
#define CMD_CTRL_ENABLE_B       0x42    // 使能电机B
#define CMD_CTRL_DISABLE_B      0x43    // 失能电机B
#define CMD_CTRL_RESET          0x44    // 复位系统
#define CMD_CTRL_CALIBRATE      0x45    // 校准
#define CMD_CTRL_SAVE_PARAMS    0x46    // 保存参数到Flash
#define CMD_CTRL_LOAD_PARAMS    0x47    // 从Flash加载参数

// 流式数据 (0x60-0x7F)
#define CMD_STREAM_START        0x60    // 开始流式传输
#define CMD_STREAM_STOP         0x61    // 停止流式传输
#define CMD_STREAM_DATA         0x62    // 流式数据包

// 应答 (0x80-0xFF)
#define CMD_ACK_OK              0x80    // 应答成功
#define CMD_ACK_ERROR           0x81    // 应答错误
#define CMD_ACK_INVALID_CMD     0x82    // 无效命令
#define CMD_ACK_INVALID_DATA    0x83    // 无效数据
#define CMD_ACK_CRC_ERROR       0x84    // CRC错误
#define CMD_ACK_TIMEOUT         0x85    // 超时

/* ======================== 数据结构 ======================== */

/**
 * @brief 协议帧结构
 */
typedef struct {
    uint8_t head;                           // 帧头
    uint8_t len;                            // 数据长度
    uint8_t cmd;                            // 命令码
    uint8_t seq;                            // 序列号
    uint8_t data[PROTOCOL_MAX_DATA_LEN];   // 数据
    uint16_t crc;                           // CRC校验
    uint8_t end;                            // 帧尾
} Protocol_Frame_t;

/**
 * @brief 系统状态数据包 (CMD_READ_STATUS)
 */
typedef struct __attribute__((packed)) {
    uint8_t motor_a_state;      // 电机A状态 (0=停止 1=运行 2=故障)
    uint8_t motor_b_state;      // 电机B状态
    uint16_t vbus_mv;           // 母线电压(mV)
    int16_t temp_degc;          // 温度(°C × 10)
    uint32_t error_flags;       // 错误标志位
    uint32_t run_time_ms;       // 运行时间(ms)
} StatusData_t;

/**
 * @brief 电机状态数据包 (CMD_READ_MOTOR_A/B)
 */
typedef struct __attribute__((packed)) {
    int16_t current_q_ma;       // q轴电流(mA)
    int16_t current_d_ma;       // d轴电流(mA)
    int16_t speed_rpm;          // 速度(RPM)
    int32_t position_deg;       // 位置(°× 100)
    uint16_t pwm_duty;          // PWM占空比(‰)
    int16_t target_current;     // 目标电流
    int16_t target_speed;       // 目标速度
    int32_t target_position;    // 目标位置
} MotorData_t;

/**
 * @brief ADC数据包 (CMD_READ_ADC)
 */
typedef struct __attribute__((packed)) {
    uint16_t vbus_raw;          // Vbus ADC原始值
    uint16_t motor_a_ia;        // 电机A Ia
    uint16_t motor_a_ib;        // 电机A Ib
    uint16_t motor_a_ic;        // 电机A Ic
    uint16_t motor_b_ia;        // 电机B Ia
    uint16_t motor_b_ib;        // 电机B Ib
    uint16_t motor_b_ic;        // 电机B Ic
} ADCData_t;

/**
 * @brief 编码器数据包 (CMD_READ_ENCODER_A/B)
 */
typedef struct __attribute__((packed)) {
    uint16_t raw_angle;         // 原始角度 (0-16383)
    int16_t speed_rpm;          // 速度(RPM)
    uint8_t status;             // 状态 (0=正常 1=磁场弱 2=通信错误)
} EncoderData_t;

/**
 * @brief PID参数数据包 (CMD_WRITE_PID_xxx)
 */
typedef struct __attribute__((packed)) {
    float kp;                   // 比例系数
    float ki;                   // 积分系数
    float kd;                   // 微分系数
    float output_limit;         // 输出限幅
} PIDParams_t;

/**
 * @brief 目标值设置 (CMD_WRITE_TARGET_A/B)
 */
typedef struct __attribute__((packed)) {
    uint8_t mode;               // 控制模式 (0=电流 1=速度 2=位置)
    int16_t target_current;     // 目标电流(mA)
    int16_t target_speed;       // 目标速度(RPM)
    int32_t target_position;    // 目标位置(°× 100)
} TargetData_t;

/**
 * @brief 接收状态机
 */
typedef enum {
    RX_STATE_IDLE = 0,          // 空闲
    RX_STATE_HEAD,              // 等待帧头
    RX_STATE_LEN,               // 接收长度
    RX_STATE_CMD,               // 接收命令
    RX_STATE_SEQ,               // 接收序列号
    RX_STATE_DATA,              // 接收数据
    RX_STATE_CRC_H,             // 接收CRC高字节
    RX_STATE_CRC_L,             // 接收CRC低字节
    RX_STATE_END                // 接收帧尾
} RxState_t;

/**
 * @brief 协议控制块
 */
typedef struct {
    // UART句柄
    UART_HandleTypeDef *huart;
    
    // 接收缓冲区
    uint8_t rx_buf[PROTOCOL_RX_BUF_SIZE];
    uint16_t rx_index;
    RxState_t rx_state;
    
    // 当前接收帧
    Protocol_Frame_t rx_frame;
    uint16_t rx_data_cnt;
    
    // 发送缓冲区
    uint8_t tx_buf[PROTOCOL_TX_BUF_SIZE];
    bool tx_busy;
    
    // 序列号
    uint8_t tx_seq;
    
    // 统计信息
    uint32_t rx_frame_cnt;      // 接收帧计数
    uint32_t tx_frame_cnt;      // 发送帧计数
    uint32_t rx_error_cnt;      // 接收错误计数
    uint32_t crc_error_cnt;     // CRC错误计数
} Protocol_CB_t;

/* ======================== 函数声明 ======================== */

/**
 * @brief 初始化协议
 * @param huart UART句柄
 */
void BSP_Protocol_Init(UART_HandleTypeDef *huart);

/**
 * @brief 协议周期性处理 (在main循环中调用)
 */
void BSP_Protocol_Process(void);

/**
 * @brief UART接收完成回调 (在HAL_UART_RxCpltCallback中调用)
 */
void BSP_Protocol_RxCallback(void);

/**
 * @brief 发送数据帧
 * @param cmd 命令码
 * @param data 数据指针
 * @param len 数据长度
 * @return true=成功 false=失败
 */
bool BSP_Protocol_SendFrame(uint8_t cmd, const uint8_t *data, uint8_t len);

/**
 * @brief 发送应答帧
 * @param cmd 应答命令码
 * @param seq 序列号
 * @param data 数据指针
 * @param len 数据长度
 * @return true=成功 false=失败
 */
bool BSP_Protocol_SendAck(uint8_t cmd, uint8_t seq, const uint8_t *data, uint8_t len);

/**
 * @brief 获取统计信息
 * @param rx_cnt 接收帧计数
 * @param tx_cnt 发送帧计数
 * @param err_cnt 错误计数
 */
void BSP_Protocol_GetStats(uint32_t *rx_cnt, uint32_t *tx_cnt, uint32_t *err_cnt);

/* ======================== 命令处理回调 ======================== */

/**
 * @brief 命令处理回调函数 (用户需要实现)
 * @param frame 接收到的帧
 * @note 在该函数中处理具体命令并发送应答
 */
void BSP_Protocol_CmdCallback(Protocol_Frame_t *frame);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_PROTOCOL_H */
