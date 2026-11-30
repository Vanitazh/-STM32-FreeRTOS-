#ifndef _BSP_BUZZER_H_
#define _BSP_BUZZER_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/******************     宏定义     ******************/

/* 每个PWM周期计数500次 */
#define BSP_BUZZER_PERIOD_COUNTS		500U

/****************    函数外部声明    ****************/
void BSP_BUZZER_Init(void);
void BSP_BUZZER_SetCompare(uint16_t compare);

#endif


