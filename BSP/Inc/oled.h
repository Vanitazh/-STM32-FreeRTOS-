#ifndef _OLED_H_
#define _OLED_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/****************    函数外部声明    ****************/
HAL_StatusTypeDef MY_OLED_Init(void);
HAL_StatusTypeDef MY_OLED_Fill(uint8_t pattern);
HAL_StatusTypeDef MY_OLED_Clear(void);
HAL_StatusTypeDef MY_OLED_ShowString(uint8_t x, uint8_t page, const char *text);

#endif


