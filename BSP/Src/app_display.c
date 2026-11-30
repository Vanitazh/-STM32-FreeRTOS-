#include "app_display.h"
#include "app_control.h"
#include "app_settings.h"
#include "app_alarm.h"
#include "oled.h"
#include <stdio.h>



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_display.c
*              .\Drivers\BSP\inc\app_display.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-13
* @brief     ：应用显示模块实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

#define APP_DISPLAY_LINE_CHARS					21U						/* 一行最多显示21个6像素宽字符 */
#define APP_DISPLAY_BUFFER_SIZE					22U						/* 21个字符，加1个字符串结束符 */


/**************************************************************************/



/**************************************************************************/
/* 结构体定义 */

/* 传感器显示状态 */
typedef enum
{
	DISPLAY_SENSOR_WAIT = 0,									/* 启动后尚未收到采集结果 */
	DISPLAY_SENSOR_OK,												/* 最近一次采集结果有效 */
	DISPLAY_SENSOR_ERROR											/* 采集失败或接收超时 */
}display_sensor_state_t;


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/* 保存最近一次有效温湿度，仅由Task1访问 */
static gxht3l_data_t display_sensor_data = {0};

/* 当前传感器显示状态 */
static display_sensor_state_t display_sensor_state = DISPLAY_SENSOR_WAIT;

/* 本次刷新时读取到的参数保存状态 */
app_settings_status_t settings_status;


/**************************************************************************/



/**********************************************************
* @funcName ：APP_Display_WriteLine
* @brief    ：显示一行文字，并用空格覆盖旧内容
* @param    ：page 							--- 页号，范围0-7
*							text 							--- 要显示的字符串
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
static HAL_StatusTypeDef APP_Display_WriteLine(uint8_t page, const char *text)
{
	char line[APP_DISPLAY_BUFFER_SIZE];					/* 补齐空格后的整行文字 */
	uint8_t index = 0;													/* 当前处理的字符下标 */
	
	if(text == NULL){
		return HAL_ERROR;
	}
	
	/* 复制文字，最多复制21个字符 */
	while((index < APP_DISPLAY_LINE_CHARS) && (text[index] != '\0')){
		line[index] = text[index];
		index++;
	}
	
	/* 剩余位置填空格，清除上一帧残留字符 */
	while(index < APP_DISPLAY_LINE_CHARS){
		line[index] = ' ';
		index++;
	}
	
	/* 最后一个位置放字符串结束符 */
	line[APP_DISPLAY_LINE_CHARS] = '\0';
	
	return MY_OLED_ShowString(0, page, line);
}



/**********************************************************
* @funcName ：APP_Display_Init
* @brief    ：初始化显示状态并绘制初始画面
* @param    ：void
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef APP_Display_Init(void)
{
	HAL_StatusTypeDef status;							/* 保存OLED清屏结果 */
	
	display_sensor_data.temperature_x10 = 0;									/* 初始化接收温度为0 */
	display_sensor_data.humidity_x10		= 0;									/* 初始化接收湿度为0 */
	display_sensor_state = DISPLAY_SENSOR_WAIT;								/* 传感器等待接收数据 */
	
	status = MY_OLED_Clear();
	
	if(status != HAL_OK){
		return status;
	}
	
	return APP_Display_Refresh();
}



/**********************************************************
* @funcName ：APP_Display_UpdateSensor
* @brief    ：更新显示模块保存的采集结果
* @param    ：data 	--- 有效数据的地址; 异常时允许传NULL
*							valid --- 1表示有效，0表示异常
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Display_UpdateSensor(const gxht3l_data_t *data, uint8_t valid)
{
	if((valid == 1) && (data != NULL)){
		/* 复制整份温湿度数据 */
		display_sensor_data = *data;
		display_sensor_state = DISPLAY_SENSOR_OK;
	}
	else{
		/* 异常时保留旧数据，但刷新画面时不显示它 */
		display_sensor_state = DISPLAY_SENSOR_ERROR;
	}
}



/**********************************************************
* @funcName ：APP_Display_Refresh
* @brief    ：刷新温湿度、模式、输出占空比及传感器状态
* @param    ：void
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef APP_Display_Refresh(void)
{
	char text[APP_DISPLAY_BUFFER_SIZE];								/* 格式化一行文字的缓冲区 */
	
	app_control_status_t control_status = {0};
	
	/* 从控制模块获取的模式和占空比副本 */
	int32_t temperature_abs;						 /* 温度绝对值，单位0.1°C */
	const char *temperature_sign;				 /* 正温度为空字符串，负温度为"-" */
	
	HAL_StatusTypeDef status;						 /* 保存每次显示操作的结果 */
	
	uint8_t alarm_flags;								 /* 刷新读取到的报警标志，可同时包含多个报警 */
	
	/* 读取当前控制状态 */
	APP_Control_GetStatus(&control_status);
	
	
	/*****************    第0页：标题    ****************/
	status = APP_Display_WriteLine(0, "CABINET MONITOR");
	
	if(status != HAL_OK){
		return status;
	}
	
	/***************    第1页：按键显示    ***************/
	if(control_status.mode == APP_MODE_AUTO){
		status = APP_Display_WriteLine(1, "K2 UP K3 DOWN");
	}
	else{
		/* 手动模式下清除自动设置提示 */
		status = APP_Display_WriteLine(1, "");
	}
	
	if(status != HAL_OK){
		return status;
	}
	
	
	/*****************    第2页：温度    *****************/
	if(display_sensor_state == DISPLAY_SENSOR_OK){
		temperature_abs = display_sensor_data.temperature_x10;
		temperature_sign = "";
		
		if(temperature_abs < 0){
			temperature_abs = -temperature_abs;
			temperature_sign = "-";
		}
		
		snprintf(text, sizeof(text), "TEMP:%s%ld.%ld C",
						 temperature_sign,
						 (long)(temperature_abs / 10),
						 (long)(temperature_abs % 10));
	}
	else{
		snprintf(text, sizeof(text), "TEMP:--");
	}
	
	status = APP_Display_WriteLine(2, text);
	
	if(status != HAL_OK){
		return status;
	}
	
	/*****************    第3页：湿度    *****************/
	if(display_sensor_state == DISPLAY_SENSOR_OK){
		snprintf(text, sizeof(text), "HUM:%u.%u%%",
						 (unsigned int)(display_sensor_data.humidity_x10 / 10),
						 (unsigned int)(display_sensor_data.humidity_x10 % 10));
	}
	else{
		snprintf(text, sizeof(text), "HUM:--");
	}
	
	status = APP_Display_WriteLine(3, text);
	
	if(status != HAL_OK){
		return status;
	}
	
	/*************    第4页：参数保存状态    **************/
	settings_status = APP_Settings_GetStatus();
	
	switch(settings_status)
	{
		case APP_SETTINGS_STATUS_SAVED:{
			status = APP_Display_WriteLine(4, "SAVE:OK");
			break;
		}
		
		case APP_SETTINGS_STATUS_PENDING:{
			status = APP_Display_WriteLine(4, "SAVE:WAIT");
			break;
		}
		
		case APP_SETTINGS_STATUS_SAVING:{
			status = APP_Display_WriteLine(4, "SAVE:BUSY");
			break;
		}
		
		case APP_SETTINGS_STATUS_ERROR:{
			status = APP_Display_WriteLine(4, "SAVE:ERROR");
			break;
		}
	}
	
	if(status != HAL_OK){
		return status;
	}
	
	/*************    第5页：启动温度设置    **************/
	snprintf(text, sizeof(text), "START:%d.%d C",
					 (int)(control_status.start_temperature_x10 / 10),
					 (int)(control_status.start_temperature_x10 % 10));
	
	status = APP_Display_WriteLine(5,text);
	
	if(status != HAL_OK){
		return status;
	}
	
	/**************    第6页：模式和输出    **************/
	snprintf(text, sizeof(text), "%s OUT:%u%%",
		(control_status.mode == APP_MODE_AUTO) ? "AUTO" : "MANUAL",
	  (unsigned int)control_status.output_duty);
	
	status = APP_Display_WriteLine(6, text);
	
	if(status != HAL_OK){
		return status;
	}
	
	/*********    第7页：传感器状态及报警原因    *********/
	/* 获取报警模块记录当前的报警原因 */
	alarm_flags = APP_Alarm_GetFlags();
	
	/* 两种报警同时存在 */
	if((alarm_flags & APP_ALARM_FLAG_HIGH) != 0U &&
		 (alarm_flags & APP_ALARM_FLAG_SENSOR) != 0U)
	{
		return APP_Display_WriteLine(7, "SENSOR:ERROR ALM:BOTH");
	}
	
	/* 只有传感器异常报警 */
	if((alarm_flags & APP_ALARM_FLAG_SENSOR) != 0U){
		return APP_Display_WriteLine(7, "SENSOR:ERROR ALM:SENS");
	}
	
	/* 只有高温报警，此时最近提交的传感器数据有效 */
	if((alarm_flags & APP_ALARM_FLAG_HIGH) != 0U){
		return APP_Display_WriteLine(7, "SENSOR:OK ALM:HIGH");
	}
	
	/* 没有报警，沿用传感器状态显示 */
	if(display_sensor_state == DISPLAY_SENSOR_OK){
		return APP_Display_WriteLine(7, "SENSOR:OK");
	}
	else if(display_sensor_state == DISPLAY_SENSOR_WAIT){
		return APP_Display_WriteLine(7, "SENSOR:WAIT");
	}
	else{
		return APP_Display_WriteLine(7, "SENSOR:ERROR");
	}
}



