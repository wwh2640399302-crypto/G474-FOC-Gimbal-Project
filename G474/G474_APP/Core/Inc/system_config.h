/**
  ******************************************************************************
  * @file           : system_config.h  
  * @brief          : 系统全局配置文件
  * @date           : 2026-01-29
  ******************************************************************************
  */

#ifndef __SYSTEM_CONFIG_H
#define __SYSTEM_CONFIG_H

/* ==================== 硬件配置 ==================== */
#define SYSTEM_CLOCK_MHZ        170
#define VREF_VOLTAGE            2.5f
#define VBUS_MAX                12.6f       // 3S锂电池
#define VBUS_MIN                9.0f

/* ==================== 电机配置 ==================== */
#define MOTOR_POLE_PAIRS        7           // 极对数
#define MOTOR_RATED_CURRENT     2.0f        // 额定电流(A)
#define MOTOR_MAX_CURRENT       5.0f        // 最大电流(A)
#define MOTOR_MAX_SPEED_RPM     3000.0f     // 最大转速

/* ==================== FOC控制参数 ==================== */
// 电流环PID参数
#define CURRENT_KP              0.5f
#define CURRENT_KI              50.0f
#define CURRENT_KD              0.0f

// 速度环PID参数
#define SPEED_KP                0.1f
#define SPEED_KI                0.5f
#define SPEED_KD                0.001f

// 位置环PID参数
#define POSITION_KP             5.0f
#define POSITION_KI             0.0f
#define POSITION_KD             0.1f

/* ==================== PWM配置 ==================== */
#define PWM_FREQUENCY_KHZ       30          // PWM频率
#define PWM_DEADTIME_NS         400         // 死区时间

/* ==================== 采样配置 ==================== */
#define ADC_SAMPLE_TIME_US      3           // ADC采样时间
#define CURRENT_FILTER_COEFF    0.3f        // 电流滤波系数

/* ==================== 编码器配置 ==================== */
#define ENCODER_RESOLUTION      16384       // MT6825 14位
#define ENCODER_PPR             (ENCODER_RESOLUTION * 4)

/* ==================== LCD配置 ==================== */
#define LCD_WIDTH               180
#define LCD_HEIGHT              90
#define LCD_REFRESH_RATE_HZ     20

/* ==================== 通信配置 ==================== */
#define UART_BAUDRATE           921600
#define UART_RX_BUFFER_SIZE     256
#define UART_TX_BUFFER_SIZE     512

/* ==================== WS2812配置 ==================== */
#define WS2812_LED_COUNT        1
/* WS2812_BUFFER_SIZE已在bsp_ws2812.h中定义 */

/* ==================== 任务周期配置 ==================== */
#define TASK_FOC_FREQ_HZ        30000       // FOC控制频率
#define TASK_SPEED_FREQ_HZ      1000        // 速度环频率
#define TASK_POSITION_FREQ_HZ   500         // 位置环频率
#define TASK_UI_FREQ_HZ         20          // UI刷新频率

/* ==================== 功能开关 ==================== */
#define ENABLE_UART_DEBUG       1           // 串口调试
#define ENABLE_LCD_DISPLAY      1           // LCD显示
#define ENABLE_WS2812_STATUS    1           // WS2812状态灯
#define ENABLE_ENCODER_CHECK    1           // 编码器校验

/* ==================== 版本信息 ==================== */
#define FIRMWARE_VERSION_MAJOR  1
#define FIRMWARE_VERSION_MINOR  0
#define FIRMWARE_VERSION_PATCH  0
#define FIRMWARE_BUILD_DATE     "2026-01-29"

#endif /* __SYSTEM_CONFIG_H */
