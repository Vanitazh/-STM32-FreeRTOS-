#include "app_alarm.h"
#include "led.h"
#include "buzzer.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_alarm.c
*              .\Drivers\BSP\inc\app_alarm.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-19
* @brief     ：异常警报功能实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* 温度参数，单位：0.1°C */
#define APP_ALARM_HIGH_ON_X10					450										/* 达到45.0°C，进入高温报警 */
#define APP_ALARM_HIGH_OFF_X10				430										/* 降到43.0°C，解除高温报警 */

/* 报警时每250ms翻转一次灯，完整亮灭周期约500ms */
#define APP_ALARM_LED_INTERVAL_MS			250U

/* 每次鸣叫持续时间，单位：ms */
#define APP_ALARM_BUZZER_ON_MS				100U

/* 两次鸣叫之间的静音时间，单位：ms */
#define APP_ALARM_BUZZER_OFF_MS				900U


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/* 1：存在高温报警；0：没有高温报警 */
static uint8_t high_temperature_alarm = 0;

/* 1：存在传感器异常；0：没有传感器异常 */
static uint8_t sensor_error_alarm = 0;

/* 上一次处理时是否处于报警状态，识别刚进入报警 */
static uint8_t last_alarm_active = 0;

/* 最近一次改变LED3状态时的HAL毫秒计数 */
static uint32_t last_led_time = 0;

/* 1：当前正在鸣叫；0：当前处于静音阶段 */
static uint8_t buzzer_active = 0;

/* 当前鸣叫或静音阶段开始时的HAL毫秒计数 */
static uint32_t buzzer_phase_start_time = 0;


/**************************************************************************/



/**********************************************************
* @funcName ：APP_Alarm_Init
* @brief    ：初始化报警状态及LED3
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Alarm_Init(void)
{
	/* 初始化报警状态 */
	high_temperature_alarm = 0;
	sensor_error_alarm     = 0;
	
	/* 初始化报警指示状态 */
	last_alarm_active = 0;
	buzzer_active			= 0;
	
	/* 初始化各自的计时起点 */
	last_led_time 					= HAL_GetTick();
	buzzer_phase_start_time = last_led_time;
	
	/* 初始关闭报警输出 */
	LED3_OFF;
	MY_BUZZER_Off();
}



/**********************************************************
* @funcName ：APP_Alarm_UpdateTemperature
* @brief    ：根据温度和有效性更新报警条件
* @param    ：temperature_x10 --- 温度，单位：0.1°C
*							valid						--- 1表示有效，0表示采集异常或超时
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Alarm_UpdateTemperature(int16_t temperature_x10, uint8_t valid)
{
	if(valid == 0){
		/* 数据无效时，不使用传入温度判断高温是否解除 */
		sensor_error_alarm = 1;
		return;
	}
	
	/* 收到有效数据，解除传感器异常 */
	sensor_error_alarm = 0;
	
	if(temperature_x10 >= APP_ALARM_HIGH_ON_X10){
		high_temperature_alarm = 1;
	}
	else if(temperature_x10 <= APP_ALARM_HIGH_OFF_X10){
		high_temperature_alarm = 0;
	}
	else{
		/* 温度位于回差区间，保持已有高温报警状态 */
	}
}



/**********************************************************
* @funcName ：APP_Alarm_Process
* @brief    ：根据报警状态控制LED3及蜂鸣器
* @param    ：void
* @retval   ：void
* @details  ：由Task1周期调用，不使用延时等待
* @fn       ：
************************************************************/
void APP_Alarm_Process(void)
{
	/* 当前HAL毫秒计数 */
	uint32_t current_time = HAL_GetTick();
	
	/* 1：至少存在一种报警；0：没有报警 */
	uint8_t alarm_active;
	
	alarm_active = ((high_temperature_alarm != 0) ||
									(sensor_error_alarm != 0)) ? 1U : 0U;
	
	/******************   无报警   ******************/
	if(alarm_active == 0){
		/* 报警解除后，关闭灯光和声音 */
		LED3_OFF;
		MY_BUZZER_Off();
		
		/* 为下一次报警重新进入做准备 */
		last_alarm_active = 0;
		buzzer_active			= 0;
		
		return;
	}
	
	/*****************   刚进入报警   *****************/
	if(last_alarm_active == 0){
		/* 立刻点亮LED3, 并开始第一次鸣叫 */
		LED3_ON;
		MY_BUZZER_On();
		
		/* 分别记录灯光和声音的计时起点 */
		last_led_time 					= current_time;
		buzzer_phase_start_time = current_time;
		
		/* 保持当前输出状态 */
		last_alarm_active = 1;
		buzzer_active 		= 1;
		
		return;
	}
	
	/***************   持续报警：灯光   ***************/
	if((uint32_t)(current_time - last_led_time) >= APP_ALARM_LED_INTERVAL_MS){
		/* 到达间隔后翻转LED3 */
		LED3_TOGGLE;
		last_led_time = current_time;
	}
	
	/***************   持续报警：声音   ***************/
	if(buzzer_active != 0){
		/* 当前正在鸣叫，检查是否已经达到100ms */
		if((uint32_t)(current_time - buzzer_phase_start_time) >= APP_ALARM_BUZZER_ON_MS){
			MY_BUZZER_Off();
			
			/* 转入静音阶段，并重新计时 */
			buzzer_active = 0;
			buzzer_phase_start_time = current_time;
		}
	}
	else{
		/* 当前处于静音，检查是否已经达到900ms */
		if((uint32_t)(current_time - buzzer_phase_start_time) >= APP_ALARM_BUZZER_OFF_MS){
			MY_BUZZER_On();
			
			/* 转入鸣叫阶段，并重新计时 */
			buzzer_active = 1;
			buzzer_phase_start_time = current_time;
		}
	}
}



/**********************************************************
* @funcName ：APP_Alarm_GetFlags
* @brief    ：获取当前报警原因
* @param    ：void
* @retval   ：uint8_t --- 报警标志，各位含义见头文件
* @details  ：仅查询报警状态，不修改状态，不操作硬件
*							当前由Task1调用
* @fn       ：
************************************************************/
uint8_t APP_Alarm_GetFlags(void)
{
	/* 本次返回的报警标志，初始为无报警 */
	uint8_t flags = APP_ALARM_FLAG_NONE;
	
	if(high_temperature_alarm != 0){
		/* 加入高温报警标志，保留其他位 */
		flags |= APP_ALARM_FLAG_HIGH;
	}
	
	if(sensor_error_alarm != 0){
		/* 加入传感器异常标志，保留其他位 */
		flags |= APP_ALARM_FLAG_SENSOR;
	}
	
	return flags;
}




