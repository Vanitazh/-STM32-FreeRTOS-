#include "app_control.h"
#include "app_settings.h"
#include "dc_motor.h"
#include "led.h"
#include <stdio.h>



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_control.c
*              .\Drivers\BSP\inc\app_control.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-28
* @brief     ：运行模式管理实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* 温度设置参数 */
#define APP_START_DEFAULT_X10				APP_SETTINGS_DEFAULT_X10						/* 默认启动温度：28.0°C */
#define APP_START_MIN_X10						APP_SETTINGS_MIN_X10								/* 最低可设置温度：20.0°C */
#define APP_START_MAX_X10						APP_SETTINGS_MAX_X10								/* 最高可设置温度：40.0°C */
#define APP_START_STEP_X10					10																	/* 每次调整幅度：1.0°C */

/* 各阈值相对于低档启动温度的偏移，单位均为0.1°C */
#define APP_STOP_OFFSET_X10					20																	/* 停止温度比启动温度低2°C */
#define APP_MID_ON_OFFSET_X10				20																	/* 中档启动温度高2°C */
#define APP_HIGH_ON_OFFSET_X10			40																	/* 高档启动温度高4°C */
#define APP_MID_DOWN_OFFSET_X10			10																	/* 中档降到低档的温度高1°C */
#define APP_HIGH_DOWN_OFFSET_X10		30																	/* 高档降到中档的温度高3°C */

/* 自动模式各挡位占空比 */
#define APP_AUTO_LOW_DUTY						40
#define APP_AUTO_MID_DUTY						70
#define APP_AUTO_HIGH_DUTY					100

/* 电机启动助力时间，单位为ms */
#define APP_MOTOR_START_TIME_MS			500U


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */
static app_control_t app_control;

/* 根据温度判断得到的自动占空比 */
static uint8_t auto_duty = 0;

/* 当前模式要求的目标占空比 */
static uint8_t target_duty = 0;

/* 上一次实际写入电机驱动的占空比 */
static uint8_t output_duty = 0;

/* 是否处于启动助力阶段 */
static uint8_t start_boost_active = 0;

/* 启动助力开始时的HAL毫秒计数 */
static uint32_t start_boost_time = 0;

/* 当前设置的自动低档启动温度，单位：0.1°C */
static int16_t	auto_start_temperature_x10 = APP_START_DEFAULT_X10;

/* 最近一次收到的有效温度，单位：0.1°C */
static int16_t last_temperature_x10 = 0;

/* 最近一次提交的温度是否有效：1有效，0无效 */
static uint8_t last_temperature_valid = 0;


/**************************************************************************/



/**********************************************************
* @funcName ：APP_Control_Init
* @brief    ：初始化项目控制状态
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Control_Init(void)
{
	/* 上电默认自动模式 */
	app_control.mode = APP_MODE_AUTO;
	
	/* 默认关闭手动模式请求 */
	app_control.manual_run = 0;
	
	/* 手动启动时默认使用100%占空比 */
	app_control.manual_duty = 100;
	
	/* 初始化自动控制与电机输出状态 */
	auto_duty 	= 0;
	target_duty = 0;
	output_duty = 0;
	
	start_boost_active = 0;
	start_boost_time	 = 0;
	
	/* 从EEPROM读取启动温度：记录无效或读取失败时使用默认值 */
	auto_start_temperature_x10 = APP_Settings_Init();
	
	/* 启动时还没有收到有效测量结果 */
	last_temperature_x10 = 0;
	last_temperature_valid = 0;
	
	/* LED2灭表示手动运行请求关闭 */
	LED2_OFF;
	
	/* 设置电机PWM占空比初始化：0 */
	MY_DC_SetDuty(0);
	
	printf("系统运行模式为：自动模式\r\n");
}



/**********************************************************
* @funcName ：APP_Control_ApplyOutput
* @brief    ：根据当前模式和运行状态，确定电机目标占空比
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
static void APP_Control_ApplyOutput(void)
{
	if(app_control.mode == APP_MODE_MANUAL){
		/* 手动模式：根据运行请求和手动占空比输出 */
		if(app_control.manual_run == 1){
			target_duty = app_control.manual_duty;
		}
		else{
			target_duty = 0;
		}	
	}
	else{
		/* 自动模式：根据温度控制得到的状态输出 */
		target_duty = auto_duty;
	}
	
	/* 立刻处理一次，让停止等请求及时生效 */
	APP_Control_Process();
}



/**********************************************************
* @funcName ：APP_Control_AdjustStartTemperature
* @brief    ：增加或减少自动启动温度
* @param    ：change_x10 --- 调整量，单位：0.1°C
												 --- 正数增加，负数减少
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
static void APP_Control_AdjustStartTemperature(int16_t change_x10)
{
	/* 计算后的候选温度，先用32位变量保存，再检查范围 */
	int32_t new_temperature_x10;
	new_temperature_x10 = (int32_t)auto_start_temperature_x10 + change_x10;
	
	/* 限制最低设置值 */
	if(new_temperature_x10 < APP_START_MIN_X10){
		new_temperature_x10 = APP_START_MIN_X10;
	}
	
	/* 限制最高设置值 */
	if(new_temperature_x10 > APP_START_MAX_X10){
		new_temperature_x10 = APP_START_MAX_X10;
	}
	
	/* 到达边界后继续按键，不重复修改 */
	if(new_temperature_x10 == auto_start_temperature_x10){
		printf("[SET] 温度已达设置边界\r\n");
		return;
	}
	auto_start_temperature_x10 = (int16_t)new_temperature_x10;
	
	/* 通知参数模块：设置发送变化，稍后保存 */
	APP_Settings_RequestSave(auto_start_temperature_x10);
	
	printf("[SET] 开始温度：%d.%d C\r\n",
				 (int)(auto_start_temperature_x10 / 10),
				 (int)(auto_start_temperature_x10 % 10));
				 
	/*
	 * 最近温度有效时，立即按新设置重新判断。
	 * 没有有效数据时，保留当前自动状态，
	 * 不使用过期温度取消故障保护。
	 */
	if(last_temperature_valid == 1){
		APP_Control_UpdateTemperature(last_temperature_x10, 1);
	}
}





/**********************************************************
* @funcName ：APP_Control_HandleKey
* @brief    ：根据按键事件更新项目控制状态
* @param    ：key_value --- KEY_Scan返回的按键值
* @retval   ：void
* @details  ：
*            	KEY1     			切换自动/手动模式
*            	KEY2     			手动模式下开启运行请求
*            	KEY3					手动模式下关闭运行请求
*							LED1闪烁			系统运行指示
*							LED2亮/灭			手动运行请求开启/关闭
* @fn       ：
************************************************************/
void APP_Control_HandleKey(uint8_t key_value)
{
	switch(key_value){
		
		/* KEY1按下: 切换运行模式 */
		case 1:
		{
			if(app_control.mode == APP_MODE_AUTO)
			{
				app_control.mode = APP_MODE_MANUAL;
					
				printf("系统运行模式为：手动模式\r\n");
			}
			else
			{
				app_control.mode = APP_MODE_AUTO;
					
				printf("系统运行模式为：自动模式\r\n");
			}
			
			/* 每次切换模式都要清除旧的手动请求，
			 * 避免重新进入手动模式时自动恢复之前的运行请求 */
			app_control.manual_run = 0;
			LED2_OFF;
			
			break;
		}
		
		/* KEY2按下: 仅在手动模式下开启运行请求 */
		case 2:
		{
			if(app_control.mode == APP_MODE_MANUAL){
				if(app_control.manual_run == 0){
					/* 当前停止：开启运行请求，占空比为：100% */
					app_control.manual_run = 1;
					app_control.manual_duty = 100;
				}
				else{
					/* 当前运行：按100% -> 70% -> 40% ->100%循环 */
					if(app_control.manual_duty == 100){
						app_control.manual_duty = 70;
					}
					else if(app_control.manual_duty == 70){
						app_control.manual_duty = 40;
					}
					else{
						app_control.manual_duty = 100;
					}
				}
				
				/* LED2亮 --- 手动运行请求开启 */
				LED2_ON;
				
				printf("[APP] 手动运行请求：开启。占空比：%u%%\r\n",(unsigned int)app_control.manual_duty);
			}
			else{
				/* 自动模式：KEY使启动温度增加1°C */
				APP_Control_AdjustStartTemperature(APP_START_STEP_X10);
			}
			
			break;
		}
		
		/* KEY3按下: 仅在手动模式下关闭运行请求 */
		case 3:
		{
			if(app_control.mode == APP_MODE_MANUAL)
			{
				app_control.manual_run = 0;					/* 手动关闭运行请求 */
				LED2_OFF;
				
				printf("[APP] 手动运行请求：关闭\r\n");
			}
			else
			{
				/* 自动模式：KEY3使启动温度降低1°C */
				APP_Control_AdjustStartTemperature(-APP_START_STEP_X10);
			}
			
			break;
		}
		
		default:
			/* 无按键事件，不处理 */
			break;
	}
	
	/****************    更新电机输出    ****************/
	/* 按键处理完成后，按当前控制状态更新电机 */
	APP_Control_ApplyOutput();
}



/**********************************************************
* @funcName ：APP_Control_UpdateTemperature
* @brief    ：根据温度和当前设置，更新自动挡位
* @param    ：temperature_x10 ---  温度，单位：0.1°C
*							valid 				 ---	1有效，0异常
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Control_UpdateTemperature(int16_t temperature_x10, uint8_t valid)
{
	/* 根据当前设置计算各阈值，单位：0.1°C */
	int16_t low_on_x10 		 = auto_start_temperature_x10;
	int16_t mid_on_x10 		 = auto_start_temperature_x10 + APP_MID_ON_OFFSET_X10;
	int16_t high_on_x10 	 = auto_start_temperature_x10 + APP_HIGH_ON_OFFSET_X10;
	int16_t stop_x10 			 = auto_start_temperature_x10 - APP_STOP_OFFSET_X10;
	int16_t mid_down_x10 	 = auto_start_temperature_x10 + APP_MID_DOWN_OFFSET_X10;
	int16_t high_down_x10  = auto_start_temperature_x10 + APP_HIGH_DOWN_OFFSET_X10;
	
	/* 保存最新的数据有效性，供按键修改设置时使用 */
	last_temperature_valid = (valid != 0) ? 1 : 0;
	
	if(last_temperature_valid == 1){
		last_temperature_x10 = temperature_x10;
	}
	
	if(last_temperature_valid == 0){
		/* 采集异常：自动模式全速通风 */
		auto_duty = APP_AUTO_HIGH_DUTY;
	}
	else if(temperature_x10 <= stop_x10){
		auto_duty = 0;
	}
	else if(temperature_x10 >= high_on_x10){
		auto_duty = APP_AUTO_HIGH_DUTY;
	}
	else{
		switch(auto_duty)
		{
			case 0:{
				if(temperature_x10 >= mid_on_x10){
					auto_duty = APP_AUTO_MID_DUTY;
				}
				else if(temperature_x10 >= low_on_x10){
					auto_duty = APP_AUTO_LOW_DUTY;
				}
				break;
			}
			
			case APP_AUTO_LOW_DUTY:{
				if(temperature_x10 >= mid_on_x10){
					auto_duty = APP_AUTO_MID_DUTY;
				}
				break;
			}
			
			case APP_AUTO_MID_DUTY:{
				if(temperature_x10 <= mid_down_x10){
					auto_duty = APP_AUTO_LOW_DUTY;
				}
				break;
			}
			
			case APP_AUTO_HIGH_DUTY:{
				if(temperature_x10 <= mid_down_x10){
					auto_duty = APP_AUTO_LOW_DUTY;
				}
				else if(temperature_x10 <= high_down_x10){
					auto_duty = APP_AUTO_MID_DUTY;
				}
				break;
			}
			
			default:{
				auto_duty = APP_AUTO_HIGH_DUTY;
				break;
			}
		}
	}
	
	/****************    更新电机输出    ****************/
	/* 处理完成后，按当前控制状态更新电机 */
	APP_Control_ApplyOutput();
}



/**********************************************************
* @funcName ：APP_Control_Process
* @brief    ：处理启动助力，并更新实际占空比
* @param    ：void
* @retval   ：void
* @details  ：由Task1周期调用
*							从停止进入运行时，先输出100%约500ms
*							停止请求立即取消助力
* @fn       ：
************************************************************/
void APP_Control_Process(void)
{
	uint32_t current_time;									/* 本次执行函数时，读取到的HAL毫秒计数 */
	uint8_t next_duty;											/* 本次判断结束后，应该输出的占空比 */
	
	current_time = HAL_GetTick();
	
	if(target_duty == 0){
		/* 停止请求优先，立即取消助力 */
		start_boost_active = 0;
		next_duty = 0;
	}
	else{
		/* 从停止状态进入运行，开始启动助力 */
		if((output_duty == 0) && (start_boost_active == 0)){
			start_boost_active = 1;
			start_boost_time = current_time;
		}
		
		if(start_boost_active == 1){
			if((uint32_t)(current_time - start_boost_time) >= APP_MOTOR_START_TIME_MS){
				/* 助力时间结束，切换到当前目标占空比 */
				start_boost_active = 0;
				next_duty = target_duty;
			}
			else{
				/* 助力阶段先输出100% */
				next_duty = 100;
			}
		}
		else{
			next_duty = target_duty;
		}
	}
	
	/* 仅在实际占空比改变时更新驱动并打印 */
	if(next_duty != output_duty){
		MY_DC_SetDuty(next_duty);
		output_duty = next_duty;
		
		printf("[MOTOR] 目标占空比：%u%%, 实际输出占空比：%u%%\r\n",
					 (unsigned int)target_duty,
					 (unsigned int)output_duty);
	}
}



/**********************************************************
* @funcName ：APP_Control_GetStatus
* @brief    ：将当前控制状态复制给调用者
* @param    ：status --- 保存状态的结构体地址
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Control_GetStatus(app_control_status_t *status)
{
	if(status == NULL){
		return;
	}
	
	/* 提供当前设置，供OLED显示 */
	status->mode         					= app_control.mode;							/* 获取当前控制模式 */
	status->output_duty  					= output_duty;									/* 获取当前驱动占空比 */
	status->start_temperature_x10 = auto_start_temperature_x10;		/* 获取当前自动开始温度 */
}


