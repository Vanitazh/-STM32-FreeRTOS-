#include "app_settings.h"
#include "at24c02.h"
#include <stdio.h>



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_settings.c
*              .\Drivers\BSP\inc\app_settings.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-17
* @brief     ：按键设置的温度保存至E2PROM实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* EEPROM存储位置 */
#define SETTINGS_VALUE_ADDRESS				0x00U				/* 温度存储地址 */
#define SETTINGS_CHECK_ADDRESS				0x01U				/* 取反校验值存储地址 */
#define SETTINGS_INVALID_VALUE				0U					/* 无效温度标记，不在20-40范围内 */

/* 保存时间参数 */
#define SETTINGS_SAVE_DELAY_MS				2000U				/* 最后一次修改后等待2秒 */
#define SETTINGS_WRITE_WAIT_MS				10u					/* 每字节写入后至少等待10ms */
#define SETTINGS_RETRY_DELAY_MS				5000U				/* 保存失败后至少等待5秒重试 */
#define SETTINGS_WRITE_COUNT					3U					/* 一次保存需要3次字节写入 */




/**************************************************************************/



/**************************************************************************/
/* 结构体定义 */

/* 保存阶段 */
typedef enum
{
	SETTINGS_IDLE = 0,					/* 等待参数变化及延迟时间到达 */
	SETTINGS_WRITE,							/* 发送当前字节的写入请求 */
	SETTINGS_WAIT,							/* 等待当前字节内部写入完成 */
	SETTINGS_VERIFY							/* 读回参数并核对 */
}settings_state_t;


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/* 当前保存阶段 */
static settings_state_t save_state = SETTINGS_IDLE;

/* 用户最新要求保存的温度，单位：整数°C */
static uint8_t requested_value = 28;

/* 最近一次确认已保存在EEPROM中的温度；0表示没有有效记录 */
static uint8_t saved_value = SETTINGS_INVALID_VALUE;

/* 本轮保存开始时固定下来的温度，不随中途按键变化 */
static uint8_t saving_value = 28;

/* 当前写入步骤：0写无效标记，1写校验值，2写温度值 */
static uint8_t write_index = 0;

/* 本轮依次写入的3个字节 */
static uint8_t write_values[SETTINGS_WRITE_COUNT] = {0};

static const uint8_t write_addresses[SETTINGS_WRITE_COUNT] =
{
	SETTINGS_VALUE_ADDRESS,					/* 第1次：使旧记录失效 */
	SETTINGS_CHECK_ADDRESS,					/* 第2次：写入新校验值 */
	SETTINGS_VALUE_ADDRESS,					/* 第3次：写入新温度，使记录有效 */
};

/* 最近一次有效修改的HAL毫秒计数 */
static uint32_t last_change_time = 0;

/* 当前字节写入请求结束时的HAL毫秒计数 */
static uint32_t write_start_time = 0;

/* 1表示处于失败后的重试等待阶段 */
static uint8_t retry_pending = 0;

/* 最近一次保存失败时的HAL毫秒计数 */
static uint32_t failure_time = 0;


/**************************************************************************/



/**********************************************************
* @funcName ：APP_Settings_Init
* @brief    ：读取保存参数，并初始化保存状态
* @param    ：void
* @retval   ：int16_t --- 启动温度，单位：0.1°C
* @details  ：
* @fn       ：
************************************************************/
int16_t APP_Settings_Init(void)
{
	uint8_t value = 0;									/* 从EEPROM读出的温度字节 */
	uint8_t check = 0;									/* 从EEPROM读出的校验字节 */
	uint8_t expected_check;							/* 根据温度计算出的预期校验值 */
	HAL_StatusTypeDef status;						/* EEPROM通信结果 */
	
	requested_value 	=  (uint8_t)(APP_SETTINGS_DEFAULT_X10 / 10);
	saved_value 			=  SETTINGS_INVALID_VALUE;
	
	save_state      	=  SETTINGS_IDLE;
	retry_pending			=  0;
	write_index				=  0;
	last_change_time	=  HAL_GetTick();
	
	status = MY_AT24C02_ReadByte(SETTINGS_VALUE_ADDRESS, &value);
	
	if(status == HAL_OK){
		status = MY_AT24C02_ReadByte(SETTINGS_CHECK_ADDRESS, &check);
	}
	
	expected_check = (uint8_t)(value ^ 0xFFU);
	
	if((status == HAL_OK) &&
		 (value >= APP_SETTINGS_MIN_X10 / 10) &&
		 (value <= APP_SETTINGS_MAX_X10 / 10) &&
		 (check == expected_check))
	{
		requested_value = value;
		saved_value = value;
		
		printf("[SETTINGS] 加载成功，开始温度：%u C\r\n",
					 (unsigned int)value);
	}
	else{
		/*
		 * 新芯片、数据损害或读取失败，都先使用默认值。
		 * 后续由APP_Settings_Process()在延迟结束后尝试保存
		 */
		printf("[SETTINGS] 使用默认值，开始温度：%u C\r\n",
					 (unsigned int)requested_value);
	}
	
	return (int16_t)(requested_value * 10);
}



/**********************************************************
* @funcName ：APP_Settings_RequestSave
* @brief    ：记录新设置，并重新开始保存延迟计时
* @param    ：temperature_x10 --- 温度，单位：0.1°C
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void APP_Settings_RequestSave(int16_t temperature_x10)
{
	uint8_t new_value;								/* 转换后的整数摄氏度 */
	
	/* 当前版本只保存20-40°C之间的整数温度 */
	if((temperature_x10 < APP_SETTINGS_MIN_X10) ||
		 (temperature_x10 > APP_SETTINGS_MAX_X10) ||
		 ((temperature_x10 % 10) != 0))
	{
		return;
	}
	
	new_value = (uint8_t)(temperature_x10 / 10);
	
	if(new_value != requested_value){
		requested_value = new_value;
		
		/* 每次修改后，重新等待2秒 */
		last_change_time = HAL_GetTick();
	}
}



/**********************************************************
* @funcName ：APP_Settings_SaveFailed
* @brief    ：记录失败，等待之后重试
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
static void APP_Settings_SaveFailed(void)
{
	/*
	 * 本轮可能已写入无效标记，不能再认定旧记录有效。
	 */
	saved_value 	= SETTINGS_INVALID_VALUE;
	
	save_state 		= SETTINGS_IDLE;
	retry_pending = 1;
	failure_time 	= HAL_GetTick();
	
	printf("[SETTINGS] 保存失败，稍后重试\r\n");
}



/**********************************************************
* @funcName ：APP_Settings_Process
* @brief    ：周期推进EEPROM保存过程
* @param    ：void
* @retval   ：void
* @details  ：不使用延时函数等待内部写周期
*							I2C通信本身仍使用带超时的轮询接口
* @fn       ：
************************************************************/
void APP_Settings_Process(void)
{
	uint32_t current_time = HAL_GetTick();					/* 当前HAL毫秒计数 */
	
	HAL_StatusTypeDef status;												/* EEPROM通信状态 */
	
	uint8_t read_value = 0;													/* 读回的温度字节 */
	uint8_t read_check = 0;													/* 读回的校验字节 */
	
	switch(save_state)
	{
		case SETTINGS_IDLE:{
			/* 最新设置已经保存，无需再次写入 */
			if(requested_value == saved_value){
				return;
			}
			
			/* 最后一次修改后，等待至少2秒 */
			if((uint32_t)(current_time - last_change_time) < SETTINGS_SAVE_DELAY_MS){
				return;
			}
			
			/* 保存失败后，限制重试频率 */
			if(retry_pending == 1){
				if((uint32_t)(current_time - failure_time) < SETTINGS_RETRY_DELAY_MS){
					return;
				}
				
				retry_pending = 0;
			}
			
			/* 固定本轮要保存的数据 */
			saving_value = requested_value;
			
			write_values[0] = SETTINGS_INVALID_VALUE;
			write_values[1] = (uint8_t)(saving_value ^ 0xFFU);
			write_values[2] = saving_value;
			
			write_index = 0;
			save_state = SETTINGS_WRITE;
			break;
		}
		
		case SETTINGS_WRITE:{
			status = MY_AT24C02_WriteByte(write_addresses[write_index], write_values[write_index]);
			
			if(status != HAL_OK){
				APP_Settings_SaveFailed();
				return;
			}
			
			write_start_time = HAL_GetTick();
			save_state = SETTINGS_WAIT;
			break;
		}
		
		case SETTINGS_WAIT:{
			/* 等待当前字节完成内部写入 */
			if((uint32_t)(current_time - write_start_time) < SETTINGS_WRITE_WAIT_MS){
				return;
			}
			
			status = MY_AT24C02_CheckReady();
			
			if(status != HAL_OK){
				APP_Settings_SaveFailed();
				return;
			}
			
			write_index++;
			
			if(write_index < SETTINGS_WRITE_COUNT){
				save_state = SETTINGS_WRITE;
			}
			else{
				save_state = SETTINGS_VERIFY;
			}
			
			break;
		}
		
		case SETTINGS_VERIFY:{
			status = MY_AT24C02_ReadByte(SETTINGS_VALUE_ADDRESS, &read_value);
			
			if(status == HAL_OK){
				status = MY_AT24C02_ReadByte(SETTINGS_CHECK_ADDRESS, &read_check);
			}
			
			if((status == HAL_OK) &&
				 (read_value == saving_value) &&
				 (read_check == (uint8_t)(saving_value ^ 0xFFU)))
			{
				saved_value = saving_value;
				save_state  = SETTINGS_IDLE;
				retry_pending = 0;
				
				printf("[SETTINGS] 保存成功，开始温度：%u C\r\n",
							 (unsigned int)saved_value);
			}
			else{
				APP_Settings_SaveFailed();
			}
			
			break;
		}
		
		default:{
			APP_Settings_SaveFailed();
			break;
		}
	}
}



/**********************************************************
* @funcName ：APP_Settings_GetStatus
* @brief    ：获取供显示模块使用的参数保存状态
* @param    ：void
* @retval   ：app_settings_status_t --- 当前参数保存状态
* @details  ：仅查询已有变量，不访问EEPROM，不改变保存过程
*							当前由Task1调用
* @fn       ：
************************************************************/
app_settings_status_t APP_Settings_GetStatus(void)
{
	/* 保存失败后，在等待重试期间显示错误 */
	if(retry_pending != 0){
		return APP_SETTINGS_STATUS_ERROR;
	}
	
	/*
	 * 非空闲阶段包括：
	 * 发送写入请求、等待内部写入完成、读回校验。
	 * 这些阶段统一显示"正在保存"
	 */
	if(save_state != SETTINGS_IDLE){
		return APP_SETTINGS_STATUS_SAVING;
	}
	
	/*
	 * 用户当前要求的值，与已经确认保存的值不同，
	 * 说明还有新参数等待保存。
	 */
	if(requested_value != saved_value){
		return APP_SETTINGS_STATUS_PENDING;
	}
	
	/* 当前要求的值与已确认保存的值一致 */
	return APP_SETTINGS_STATUS_SAVED;
}


