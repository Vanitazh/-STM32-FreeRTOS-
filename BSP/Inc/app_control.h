#ifndef _APP_CONTROL_H_
#define _APP_CONTROL_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/********************  枚举定义  ********************/

/* 系统运行模式 */
typedef enum
{
	APP_MODE_MANUAL = 0,					/* 手动模式 */
	APP_MODE_AUTO									/* 自动模式 */
}app_mode_t;

/*******************  结构体定义  *******************/

/* 系统控制状态 */
typedef struct
{
	app_mode_t mode;							/* 当前运行模式 */
	uint8_t manual_run;						/* 手动运行请求: 0关闭，1开启 */
	uint8_t manual_duty;					/* 手动运行时的PWM占空比: 0-100 */
}app_control_t;

/* 提供给显示模块使用的控制状态副本 */
typedef struct
{
	app_mode_t mode;									/* 当前运行模式 */
	uint8_t output_duty;							/* 当前实际写入驱动的占空比，范围0-100 */
	int16_t start_temperature_x10;		/* 自动抵挡启动温度，单位：0.1°C */
}app_control_status_t;


/****************    函数外部声明    ****************/
void APP_Control_Init(void);
void APP_Control_HandleKey(uint8_t key_value);
void APP_Control_UpdateTemperature(int16_t temperature_x10, uint8_t valid);
void APP_Control_Process(void);
void APP_Control_GetStatus(app_control_status_t *status);

#endif


