#ifndef _APP_ALARM_H_
#define _APP_ALARM_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/******************     宏定义     ******************/

/* 每一种报警占用一个二进制位，允许同时记录多种报警 */
#define APP_ALARM_FLAG_NONE				 0x00U						 /* 无报警：		0000 0000 */
#define APP_ALARM_FLAG_HIGH				 0x01U						 /* 高温报警：	0000 0001 */
#define APP_ALARM_FLAG_SENSOR			 0x02U						 /* 传感器异常：0000 0010 */

/****************    函数外部声明    ****************/
void APP_Alarm_Init(void);
void APP_Alarm_UpdateTemperature(int16_t temperature_x10, uint8_t valid);
void APP_Alarm_Process(void);
uint8_t APP_Alarm_GetFlags(void);

#endif


