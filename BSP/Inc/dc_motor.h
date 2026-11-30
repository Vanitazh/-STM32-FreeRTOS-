#ifndef _DC_MOTOR_H_
#define _DC_MOTOR_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/*******************   引脚定义   *******************/
#define DC_IN1_Pin				GPIO_PIN_14
#define DC_IN1_GPIO_Port	GPIOB

#define DC_IN2_Pin				GPIO_PIN_15
#define DC_IN2_GPIO_Port	GPIOB

/****************    函数外部声明    ****************/
void MY_DC_Init(void);
void MY_DC_SetDuty(uint8_t duty);

#endif


