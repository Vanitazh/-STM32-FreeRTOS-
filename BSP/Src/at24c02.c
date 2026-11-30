#include "at24c02.h"
#include "bsp_i2c.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\at24c02.c
*              .\Drivers\BSP\inc\at24c02.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-17
* @brief     ：E2PROM字节读写和断电保留实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* A0、A1、A2接地时，AT24C02的7位设备地址 */
#define AT24C02_DEVICE_ADDRESS		0x50U



/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */



/**************************************************************************/



/**********************************************************
* @funcName ：MY_AT24C02_WriteByte
* @brief    ：发送一个字节的写入请求
* @param    ：memory_address 		--- 内部地址，范围:0x00-0xFF
*							value					 		--- 要写入的数据
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_AT24C02_WriteByte(uint8_t memory_address, uint8_t value)
{
	
	/* 正常情况下通过I2C1发送真实写入请求 */
	return MY_I2C1_WriteMemoryByte(AT24C02_DEVICE_ADDRESS, memory_address, value);
}



/**********************************************************
* @funcName ：MY_AT24C02_ReadByte
* @brief    ：读取指定地址的一个字节
* @param    ：memory_address --- 内部地址，范围:0x00-0xFF
*							value					 --- 保存读取结果的变量地址
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_AT24C02_ReadByte(uint8_t memory_address, uint8_t *value)
{
	return MY_I2C1_ReadMemoryByte(AT24C02_DEVICE_ADDRESS, memory_address, value);
}



/**********************************************************
* @funcName ：MY_AT24C02_CheckReady
* @brief    ：检测EEPROM当前是否应答
* @param    ：void
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_AT24C02_CheckReady(void)
{
	return MY_I2C1_CheckDevice(AT24C02_DEVICE_ADDRESS);
}


