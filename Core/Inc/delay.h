#ifndef _DELAY_H_
#define _DELAY_H_

/****************   外部头文件声明   ****************/
#include "stm32f1xx_hal.h"
#include <stdint.h>

/****************    函数外部声明    ****************/
void delay_init(void);
void delay_us(uint32_t us);
void delay_ms(uint16_t ms);

#endif


