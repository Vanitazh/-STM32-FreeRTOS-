#include "gxht3l.h"
#include "bsp_i2c.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_control.c
*              .\Drivers\BSP\inc\app_control.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-06
* @brief     ：I2C2初始化和传感器应答实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/**************************************************************************/



/**********************************************************
* @funcName ：MY_GXHT3L_CalculateCRC
* @brief    ：计算两个数据字节的CRC-8
* @param    ：data --- 两个待校验字节的首地址
* @retval   ：计算得到的CRC值
* @details  ：初始值0xFF，多项式0x31
* @fn       ：
************************************************************/
static uint8_t MY_GXHT3L_CalculateCRC(const uint8_t *data)
{
	uint8_t crc = 0xFF;
	uint8_t i;
	uint8_t bit;
	
	/* 每组温度或湿度数据都有两个字节 */
	for(i = 0; i < 2; i++){
		crc ^= data[i];
		
		/* 对当前字节的8个位逐位处理 */
		for(bit = 0; bit < 8; bit++){
			if((crc & 0x80) != 0){
				crc = (uint8_t)((crc << 1) ^ 0x31);
			}
			else{
				crc = (uint8_t)(crc << 1);
			}
		}
	}
	
	return crc;
}



/**********************************************************
* @funcName ：MY_GXHT3L_StartMeasure
* @brief    ：启动一次温湿度测量
* @param    ：void
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
* @details  ：0x2400: 高重复率单次测量，关闭时钟延展
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_GXHT3L_StartMeasure(void)
{
	uint8_t command[2] = {0x24, 0x00};
	
	/* 先发送命令高字节，再发送命令低字节 */
	return MY_I2C2_Transmit(GXHT3L_ADDRESS, command, 2);
}



/**********************************************************
* @funcName ：MY_GXHT3L_ReadResult
* @brief    ：读取、校验并转换温湿度数据
* @param    ：result 					--- 用于保存测量结果的结构体地址
* @retval   ：gxht3l_status_t --- 温湿度读取结果
* @details  ：启动测量并等待完成后，才能调用本函数
* @fn       ：
************************************************************/
gxht3l_status_t MY_GXHT3L_ReadResult(gxht3l_data_t *result)
{
	uint8_t buffer[6];
	uint16_t raw_temperature;
	uint16_t raw_humidity;
	
	/* 检查用于保存结果的指针 */
	if(result == NULL){
		return GXHT3L_PARAM_ERROR;
	}
	
	/* 接收温湿度数据及其CRC，共6字节 */
	if(MY_I2C2_Receive(GXHT3L_ADDRESS, buffer, 6) != HAL_OK){
		return GXHT3L_I2C_ERROR;
	}
	
	/* 校验温度数据：前两个字节对应第3个字节的CRC */
	if(MY_GXHT3L_CalculateCRC(&buffer[0]) != buffer[2]){
		return GXHT3L_CRC_ERROR;
	}
	
	/* 校验湿度数据：第4、5个字节对应第6个字节的CRC */
	if(MY_GXHT3L_CalculateCRC(&buffer[3]) != buffer[5]){
		return GXHT3L_CRC_ERROR;
	}
	
	/* 将两个8位字节拼接为一个16为原始值 */
	raw_temperature = (uint16_t)(((uint16_t)buffer[0] << 8) | buffer[1]);
	raw_humidity = (uint16_t)(((uint16_t)buffer[3] << 8) | buffer[4]);
	
	/*
	 * 温度°C = -45 + 175 x 原始温度 / 65535
	 * 湿度%  = 100 x 原始湿度 / 65535
	 *
	 * 保存时扩大10倍。
	 * 使用32位中间结果，避免乘法溢出。
	 * 加32767，用于除法时四舍五入。
   */
	result->temperature_x10 = (int16_t)(-450 + 
														(int32_t)(((uint32_t)1750 * raw_temperature + 32767U) /
																		 65535U));
	
	result->humidity_x10 = (int16_t)(((uint16_t)1000 * raw_humidity + 32767U) / 65535U);
	
	return GXHT3L_OK;
}





