#ifndef _AT24C02_H_
#define _AT24C02_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/****************    函数外部声明    ****************/
HAL_StatusTypeDef MY_AT24C02_WriteByte(uint8_t memory_address, uint8_t value);
HAL_StatusTypeDef MY_AT24C02_ReadByte(uint8_t memory_address, uint8_t *value);
HAL_StatusTypeDef MY_AT24C02_CheckReady(void);

#endif


