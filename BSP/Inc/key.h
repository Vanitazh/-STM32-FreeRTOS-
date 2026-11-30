#ifndef _KEY_H_
#define _KEY_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/********************   宏定义   ********************/
#define KEY1 HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin)			/* 读取KEY1输入电平 */
#define KEY2 HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin)			/* 读取KEY2输入电平 */
#define KEY3 HAL_GPIO_ReadPin(KEY3_GPIO_Port, KEY3_Pin)			/* 读取KEY2输入电平 */

/********************    枚举   ********************/
/* 按键消抖状态机 */
typedef enum{
	KEY_IDLE = 0,			/* 空闲状态 */
	KEY_DEBOUNCE,			/* 消抖状态 */
	KEY_WAIT_RELEASE  /* 等待松开 */
}key_state_t;

/****************    函数外部声明    ****************/
void MY_KEY_Init(void);
uint8_t KEY_Scan(void);

#endif

