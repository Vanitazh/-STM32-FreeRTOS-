#ifndef _TIME_H_
#define _TIME_H_

/****************   外部头文件声明   ****************/
#include "main.h"
#include "usart.h"

/****************    函数外部声明    ****************/
void TIM6_Init(uint16_t arr, uint16_t psc);
void TIM7_Init(uint16_t arr, uint16_t psc);
void ConfigureTimeForRunTimeStats(void);

#endif


