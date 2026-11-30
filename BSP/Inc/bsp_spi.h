#ifndef _BSP_SPI_H_
#define _BSP_SPI_H_

/****************   外部头文件声明   ****************/
#include "main.h"


/****************    函数外部声明    ****************/
void MY_SPI3_Init(void);
HAL_StatusTypeDef	MY_SPI3_Transmit(const uint8_t *data, uint16_t size);


#endif


