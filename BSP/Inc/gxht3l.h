#ifndef _GXHT3L_H_
#define _GXHT3L_H_

/****************   外部头文件声明   ****************/
#include "main.h"

/********************   宏定义   ********************/
#define GXHT3L_ADDRESS	0x44							/* GXHT3L的7位I2C地位 */


/********************  枚举定义  ********************/

/* 温湿度读取结果 */
typedef enum
{
	GXHT3L_OK = 0,							/* 读取成功 */
	GXHT3L_I2C_ERROR,						/* I2C通信失败 */
	GXHT3L_CRC_ERROR,						/* 数据校验失败 */
	GXHT3L_PARAM_ERROR,					/* 函数参数错误 */
}gxht3l_status_t;


/*******************  结构体定义  *******************/

/* 温湿度测量数据 */
typedef struct
{
	int16_t temperature_x10;		/* 温度扩大10倍，256表示25.6°C */
	uint16_t humidity_x10;			/* 湿度扩大10倍，583表示58.3%RH */
}gxht3l_data_t;


/****************    函数外部声明    ****************/
static uint8_t MY_GXHT3L_CalculateCRC(const uint8_t *data);
HAL_StatusTypeDef MY_GXHT3L_StartMeasure(void);
gxht3l_status_t MY_GXHT3L_ReadResult(gxht3l_data_t *result);

#endif


