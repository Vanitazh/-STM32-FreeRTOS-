#ifndef _APP_DISPLAY_H_
#define _APP_DISPLAY_H_

/****************   外部头文件声明   ****************/
#include "main.h"
#include "gxht3l.h"


/****************    函数外部声明    ****************/
HAL_StatusTypeDef APP_Display_Init(void);
void APP_Display_UpdateSensor(const gxht3l_data_t *data, uint8_t valid);
HAL_StatusTypeDef APP_Display_Refresh(void);


#endif


