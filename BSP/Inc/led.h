#ifndef _LED_H_
#define _LED_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/********************   宏定义   ********************/
#define LED1_ON HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET)   /* 打开LED1 */
#define LED2_ON HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET)   /* 打开LED2 */
#define LED3_ON HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET)		/* 打开LED3 */
#define LED1_OFF HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET)    /* 关闭LED1 */
#define LED2_OFF HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET)    /* 关闭LED2 */
#define LED3_OFF HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET)		/* 关闭LED3 */
#define LED1_TOGGLE HAL_GPIO_TogglePin(LED1_GPIO_Port,LED1_Pin)								/* 翻转LED1 */
#define LED2_TOGGLE HAL_GPIO_TogglePin(LED2_GPIO_Port,LED2_Pin)								/* 翻转LED2 */
#define LED3_TOGGLE HAL_GPIO_TogglePin(LED3_GPIO_Port,LED3_Pin)								/* 翻转LED3 */

/****************    函数外部声明    ****************/
void MY_LED_Init(void); 			/* LED初始化 */

#endif


