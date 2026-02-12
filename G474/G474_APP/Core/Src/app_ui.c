/**
 ******************************************************************************
 * @file    app_ui.c
 * @brief   用户界面和通信协议集成示例
 * @author  Generated for STM32G474 FOC Project
 * @date    2026-01-29
 ******************************************************************************
 * 
 * 功能说明:
 * 1. LCD显示实时电机状态
 * 2. 波形显示电流曲线
 * 3. EC11旋转编码器调节参数
 * 4. UART协议处理上位机命令
 * 
 ******************************************************************************
 */

#include "app_ui.h"
#include "bsp_st7789.h"
#include "bsp_protocol.h"
#include "bsp_ec11.h"
#include "bsp_adc.h"
#include "motor_manager.h"
#include "system_config.h"
#include "tim.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

/* ======================== 内部变量 ======================== */

static LCD_Waveform_t s_wf_current_a;  // 电机A电流波形
static LCD_Waveform_t s_wf_current_b;  // 电机B电流波形
static uint8_t s_current_page = 0;     // 当前显示页面
static uint32_t s_ui_update_tick = 0;  // UI更新时间戳

/* ======================== 页面定义 ======================== */

typedef enum {
    PAGE_STATUS = 0,    // 状态页
    PAGE_MOTOR_A,       // 电机A详情
    PAGE_MOTOR_B,       // 电机B详情
    PAGE_WAVEFORM,      // 波形页
    PAGE_MAX
} UI_Page_t;

/* ======================== UI初始化 ======================== */

void App_UI_Init(void)
{
    // 初始化LCD
    BSP_LCD_Init();
    
    // 初始化EC11
    BSP_EC11_Init(&htim3);
    
    // 初始化波形缓冲区
    BSP_LCD_WaveformInit(&s_wf_current_a, -3000, 3000, COLOR_CYAN, COLOR_BLACK);
    BSP_LCD_WaveformInit(&s_wf_current_b, -3000, 3000, COLOR_MAGENTA, COLOR_BLACK);
    
    // 显示启动画面
    BSP_LCD_Clear(COLOR_BLACK);
    BSP_LCD_ShowString(30, 20, "G474 FOC", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    BSP_LCD_ShowString(20, 40, "Dual Motor", FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    BSP_LCD_ShowString(30, 60, "V1.0.0", FONT_6X8, COLOR_YELLOW, COLOR_BLACK);
    
    HAL_Delay(1000);
    
    // 切换到状态页
    s_current_page = PAGE_STATUS;
}

/* ======================== 页面绘制 ======================== */

/**
 * @brief 绘制状态页
 */
static void UI_DrawStatusPage(void)
{
    char buf[32];
    Motor_Instance_t *motor_a = Motor_GetStatus(MOTOR_A);
    Motor_Instance_t *motor_b = Motor_GetStatus(MOTOR_B);
    
    BSP_LCD_Clear(COLOR_BLACK);
    
    // 标题
    BSP_LCD_ShowString(50, 2, "SYSTEM STATUS", FONT_6X8, COLOR_YELLOW, COLOR_BLACK);
    BSP_LCD_DrawLine(0, 12, LCD_WIDTH-1, 12, COLOR_WHITE);
    
    // 母线电压
    sprintf(buf, "Vbus: %.1fV", BSP_ADC_GetVbus());
    BSP_LCD_ShowString(5, 18, buf, FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    
    // 电机A状态
    BSP_LCD_ShowString(5, 30, "Motor A:", FONT_6X8, COLOR_CYAN, COLOR_BLACK);
    sprintf(buf, "%dRPM", (int)motor_a->speed_rpm);
    BSP_LCD_ShowString(60, 30, buf, FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%.1fA", motor_a->foc.target_iq / 1000.0f);
    BSP_LCD_ShowString(120, 30, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // 电机A进度条
    uint8_t duty_a = (uint8_t)(fabsf(motor_a->foc.target_iq) / 10.0f);
    BSP_LCD_DrawProgressBar(5, 42, 170, 8, duty_a, COLOR_CYAN, COLOR_DGRAY);
    
    // 电机B状态
    BSP_LCD_ShowString(5, 55, "Motor B:", FONT_6X8, COLOR_MAGENTA, COLOR_BLACK);
    sprintf(buf, "%dRPM", (int)motor_b->speed_rpm);
    BSP_LCD_ShowString(60, 55, buf, FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%.1fA", motor_b->foc.target_iq / 1000.0f);
    BSP_LCD_ShowString(120, 55, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // 电机B进度条
    uint8_t duty_b = (uint8_t)(fabsf(motor_b->foc.target_iq) / 10.0f);
    BSP_LCD_DrawProgressBar(5, 67, 170, 8, duty_b, COLOR_MAGENTA, COLOR_DGRAY);
    
    // 底部状态栏
    BSP_LCD_DrawLine(0, 79, LCD_WIDTH-1, 79, COLOR_WHITE);
    sprintf(buf, "CPU:%d%% FPS:%d", 43, 30);  // 示例数据
    BSP_LCD_ShowString(5, 82, buf, FONT_6X8, COLOR_YELLOW, COLOR_BLACK);
}

/**
 * @brief 绘制电机详情页
 */
static void UI_DrawMotorDetailPage(Motor_ID_t motor_id)
{
    char buf[32];
    Motor_Instance_t *motor = Motor_GetStatus(motor_id);
    uint16_t title_color = (motor_id == MOTOR_A) ? COLOR_CYAN : COLOR_MAGENTA;
    
    BSP_LCD_Clear(COLOR_BLACK);
    
    // 标题
    sprintf(buf, "MOTOR %c DETAIL", motor_id == MOTOR_A ? 'A' : 'B');
    BSP_LCD_ShowString(30, 2, buf, FONT_6X8, title_color, COLOR_BLACK);
    BSP_LCD_DrawLine(0, 12, LCD_WIDTH-1, 12, COLOR_WHITE);
    
    // 速度
    BSP_LCD_ShowString(5, 18, "Speed:", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%5d RPM", (int)motor->speed_rpm);
    BSP_LCD_ShowString(50, 18, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // 位置
    BSP_LCD_ShowString(5, 28, "Pos  :", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%6.1f deg", motor->position_rad * 57.3f);
    BSP_LCD_ShowString(50, 28, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // q轴电流
    BSP_LCD_ShowString(5, 38, "Iq   :", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%5d mA", (int)(motor->foc.i_q * 1000));
    BSP_LCD_ShowString(50, 38, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // d轴电流
    BSP_LCD_ShowString(5, 48, "Id   :", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%5d mA", (int)(motor->foc.i_d * 1000));
    BSP_LCD_ShowString(50, 48, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // PWM占空比
    BSP_LCD_ShowString(5, 58, "PWM  :", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    uint16_t duty_percent = (uint16_t)(fabsf(motor->foc.target_iq) / 100.0f);
    sprintf(buf, "%3d.%d%%", duty_percent / 10, duty_percent % 10);
    BSP_LCD_ShowString(50, 58, buf, FONT_6X8, COLOR_GREEN, COLOR_BLACK);
    
    // 目标值
    BSP_LCD_ShowString(5, 68, "Target:", FONT_6X8, COLOR_WHITE, COLOR_BLACK);
    sprintf(buf, "%5d", (int)motor->foc.target_iq);
    BSP_LCD_ShowString(50, 68, buf, FONT_6X8, COLOR_YELLOW, COLOR_BLACK);
}

/**
 * @brief 绘制波形页
 */
static void UI_DrawWaveformPage(void)
{
    BSP_LCD_Clear(COLOR_BLACK);
    
    // 标题
    BSP_LCD_ShowString(40, 2, "CURRENT WAVE", FONT_6X8, COLOR_YELLOW, COLOR_BLACK);
    BSP_LCD_DrawLine(0, 12, LCD_WIDTH-1, 12, COLOR_WHITE);
    
    // 电机A波形
    BSP_LCD_ShowString(5, 16, "Motor A", FONT_6X8, COLOR_CYAN, COLOR_BLACK);
    BSP_LCD_DrawWaveform(0, 24, LCD_WIDTH, 28, &s_wf_current_a);
    
    // 电机B波形
    BSP_LCD_ShowString(5, 56, "Motor B", FONT_6X8, COLOR_MAGENTA, COLOR_BLACK);
    BSP_LCD_DrawWaveform(0, 64, LCD_WIDTH, 24, &s_wf_current_b);
}

/* ======================== UI更新 ======================== */

void App_UI_Update(void)
{
    // 处理EC11输入
    BSP_EC11_Process();
    
    // 获取系统时间
    uint32_t tick = HAL_GetTick();
    
    // 限制更新频率为20Hz
    if (tick - s_ui_update_tick < 50) {
        return;
    }
    s_ui_update_tick = tick;
    
    // 更新波形数据
    Motor_Instance_t *motor_a = Motor_GetStatus(MOTOR_A);
    Motor_Instance_t *motor_b = Motor_GetStatus(MOTOR_B);
    BSP_LCD_WaveformAddPoint(&s_wf_current_a, (int16_t)(motor_a->foc.i_q * 1000));
    BSP_LCD_WaveformAddPoint(&s_wf_current_b, (int16_t)(motor_b->foc.i_q * 1000));
    
    // 根据当前页面刷新显示
    switch (s_current_page) {
        case PAGE_STATUS:
            UI_DrawStatusPage();
            break;
            
        case PAGE_MOTOR_A:
            UI_DrawMotorDetailPage(MOTOR_A);
            break;
            
        case PAGE_MOTOR_B:
            UI_DrawMotorDetailPage(MOTOR_B);
            break;
            
        case PAGE_WAVEFORM:
            UI_DrawWaveformPage();
            break;
            
        default:
            s_current_page = PAGE_STATUS;
            break;
    }
}

/* ======================== 回调函数 ======================== */

/**
 * @brief EC11旋转回调 (覆盖弱定义)
 */
void EC11_RotateCallback(int8_t direction, int32_t count)
{
    // 根据当前页面调节参数
    // TODO: 实现参数调节逻辑
}

/**
 * @brief EC11短按回调 - 切换页面
 */
void EC11_ShortPressCallback(void)
{
    s_current_page = (s_current_page + 1) % PAGE_MAX;
}

/**
 * @brief EC11长按回调 - 复位参数
 */
void EC11_LongPressCallback(void)
{
    // TODO: 实现参数复位
}

/* ======================== UART协议命令处理 ======================== */

/**
 * @brief 协议命令回调 (覆盖弱定义)
 */
void BSP_Protocol_CmdCallback(Protocol_Frame_t *frame)
{
    Motor_Instance_t *motor;
    uint8_t response[64];
    uint8_t response_len = 0;
    
    switch (frame->cmd) {
        case CMD_READ_STATUS: {
            StatusData_t *status = (StatusData_t *)response;
            motor = Motor_GetStatus(MOTOR_A);
            status->motor_a_state = motor->state;
            motor = Motor_GetStatus(MOTOR_B);
            status->motor_b_state = motor->state;
            status->vbus_mv = (uint16_t)(BSP_ADC_GetVbus() * 1000);
            status->temp_degc = 250;  // TODO: 添加温度传感器
            status->error_flags = 0;
            status->run_time_ms = HAL_GetTick();
            response_len = sizeof(StatusData_t);
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, response, response_len);
            break;
        }
        
        case CMD_READ_MOTOR_A:
        case CMD_READ_MOTOR_B: {
            Motor_ID_t motor_id = (frame->cmd == CMD_READ_MOTOR_A) ? MOTOR_A : MOTOR_B;
            motor = Motor_GetStatus(motor_id);
            MotorData_t *data = (MotorData_t *)response;
            data->current_q_ma = (int16_t)(motor->foc.i_q * 1000);
            data->current_d_ma = (int16_t)(motor->foc.i_d * 1000);
            data->speed_rpm = (int16_t)motor->speed_rpm;
            data->position_deg = (int32_t)(motor->position_rad * 57.3f * 100);
            data->pwm_duty = (uint16_t)(fabsf(motor->foc.target_iq) / 10.0f);
            data->target_current = (int16_t)motor->foc.target_iq;
            data->target_speed = (int16_t)motor->foc.target_speed;
            data->target_position = (int32_t)(motor->foc.target_position * 100);
            response_len = sizeof(MotorData_t);
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, response, response_len);
            break;
        }
        
        case CMD_WRITE_TARGET_A:
        case CMD_WRITE_TARGET_B: {
            if (frame->len != sizeof(TargetData_t)) {
                BSP_Protocol_SendAck(CMD_ACK_INVALID_DATA, frame->seq, NULL, 0);
                break;
            }
            Motor_ID_t motor_id = (frame->cmd == CMD_WRITE_TARGET_A) ? MOTOR_A : MOTOR_B;
            TargetData_t *target = (TargetData_t *)frame->data;
            
            // 设置控制模式
            switch (target->mode) {
                case 0:  // 电流模式
                    Motor_SetMode(motor_id, MODE_CURRENT);
                    Motor_SetTarget(motor_id, target->target_current);
                    break;
                case 1:  // 速度模式
                    Motor_SetMode(motor_id, MODE_SPEED);
                    Motor_SetTarget(motor_id, target->target_speed);
                    break;
                case 2:  // 位置模式
                    Motor_SetMode(motor_id, MODE_POSITION);
                    Motor_SetTarget(motor_id, target->target_position);
                    break;
                default:
                    BSP_Protocol_SendAck(CMD_ACK_INVALID_DATA, frame->seq, NULL, 0);
                    return;
            }
            
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, NULL, 0);
            break;
        }
        
        case CMD_CTRL_ENABLE_A:
            Motor_Enable(MOTOR_A);
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, NULL, 0);
            break;
            
        case CMD_CTRL_DISABLE_A:
            Motor_Disable(MOTOR_A);
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, NULL, 0);
            break;
            
        case CMD_CTRL_ENABLE_B:
            Motor_Enable(MOTOR_B);
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, NULL, 0);
            break;
            
        case CMD_CTRL_DISABLE_B:
            Motor_Disable(MOTOR_B);
            BSP_Protocol_SendAck(CMD_ACK_OK, frame->seq, NULL, 0);
            break;
            
        case CMD_CTRL_RESET:
            NVIC_SystemReset();
            break;
            
        default:
            BSP_Protocol_SendAck(CMD_ACK_INVALID_CMD, frame->seq, NULL, 0);
            break;
    }
}
