#ifndef _BSP_I2C_H_
#define _BSP_I2C_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/****************    函数外部声明    ****************/
void MY_I2C1_Init(void);
void MY_I2C2_Init(void);
HAL_StatusTypeDef MY_I2C1_CheckDevice(uint8_t address);
HAL_StatusTypeDef MY_I2C2_CheckDevice(uint8_t address);
HAL_StatusTypeDef MY_I2C1_WriteMemoryByte(uint8_t address, uint8_t memory_address, uint8_t value);
HAL_StatusTypeDef MY_I2C1_ReadMemoryByte(uint8_t address, uint8_t memory_address, uint8_t *value);
HAL_StatusTypeDef MY_I2C2_Transmit(uint8_t address, uint8_t *data, uint16_t size);
HAL_StatusTypeDef MY_I2C2_Receive(uint8_t address, uint8_t *data, uint16_t size);

#endif


