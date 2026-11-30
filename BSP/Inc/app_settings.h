#ifndef _APP_SETTINGS_H_
#define _APP_SETTINGS_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/*******************    宏定义    *******************/

/* 以下温度单位均位0.1°C */
#define APP_SETTINGS_DEFAULT_X10			280					/* 默认28.0°C */
#define APP_SETTINGS_MIN_X10					200					/* 最低20.0°C */
#define APP_SETTINGS_MAX_X10					400					/* 最高40.0°C */


/******************    枚举定义    ******************/

/* 提供给显示模块使用的参数保存状态 */
typedef enum
{
	APP_SETTINGS_STATUS_SAVED = 0,							/* 当前设置已保存，或启动时已读取到有效记录 */
	APP_SETTINGS_STATUS_PENDING,								/* 当前设置尚未保存，等待延迟时间到达 */
	APP_SETTINGS_STATUS_SAVING,									/* 正在执行写入，等待写入完成或读回校验 */
	APP_SETTINGS_STATUS_ERROR,									/* 保存失败，等待之后重试 */
}app_settings_status_t;


/****************    函数外部声明    ****************/
int16_t APP_Settings_Init(void);
void APP_Settings_RequestSave(int16_t temperature_x10);
void APP_Settings_Process(void);
app_settings_status_t APP_Settings_GetStatus(void);


#endif


