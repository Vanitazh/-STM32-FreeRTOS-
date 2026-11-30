#include "bsp_i2c.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_control.c
*              .\Drivers\BSP\inc\app_control.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-28
* @brief     ：I2C2初始化和传感器应答实验代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 宏定义 */

/* I2C使用的GPIO端口 */
#define BSP_I2C1_GPIO_PORT				GPIOB							/* I2C1引脚所在端口 */
#define BSP_I2C2_GPIO_PORT				GPIOB							/* I2C2引脚所在端口 */

/* I2C引脚定义 */
#define BSP_I2C1_SCL_PIN					GPIO_PIN_6				/* PB6：时钟线 */
#define BSP_I2C1_SDA_PIN					GPIO_PIN_7				/* PB7: 数据线 */
#define BSP_I2C2_SCL_PIN					GPIO_PIN_10				/* PB6：时钟线 */
#define BSP_I2C2_SDA_PIN					GPIO_PIN_11				/* PB7: 数据线 */


#define BSP_I2C1_CLOCK_HZ					100000U						/* I2C1通信频率：100kHz */
#define BSP_I2C2_CLOCK_HZ					100000U						/* I2C2通信频率：100kHz */
#define BSP_I2C1_CHECK_TRIALS			3U								/* 设备应答检测尝试次数 */
#define BSP_I2C2_CHECK_TRIALS			3U								/* 设备应答检测尝试次数 */
#define BSP_I2C1_TIMEOUT_MS				20U								/* HAL超时参数，单位：ms */
#define BSP_I2C2_TIMEOUT_MS				20U								/* HAL超时参数，单位：ms */


/**************************************************************************/



/**************************************************************************/
/* 私有变量 只允许本文件直接访问系统控制状态 */

/* I2C句柄：保存外设地址，配置参数和HAL运行状态 */
static I2C_HandleTypeDef I2C1_Handle = {0};
static I2C_HandleTypeDef I2C2_Handle = {0};

/**************************************************************************/



/**********************************************************
* @funcName ：MY_I2C1_Init
* @brief    ：初始化I2C1及其GPIO
* @param    ：void
* @retval   ：void
* @details  ：PB6 -> I2C1_SCL
*							PB7 -> I2C1_SDA
*							通信数率100kHz，7位地址模式
* @fn       ：
************************************************************/
void MY_I2C1_Init(void)
{
	GPIO_InitTypeDef I2C_GPIO_Config = {0};										/* I2C的GPIO端口配置 */
	
	/* 时钟使能			GPIOB/AFIO/I2C1 */
	__HAL_RCC_GPIOB_CLK_ENABLE();															/* 使能PB端口时钟 */
	__HAL_RCC_AFIO_CLK_ENABLE();															/* 使能引脚复位时钟 */
	__HAL_RCC_I2C1_CLK_ENABLE();															/* 使能I2C1端口时钟 */
	
	/* I2C1引脚配置 	PB6/PB7 */
	I2C_GPIO_Config.Pin 	 = BSP_I2C1_SCL_PIN | BSP_I2C1_SDA_PIN;					/* PB6/7端口配置 */
	I2C_GPIO_Config.Mode 	 = GPIO_MODE_AF_OD;															/* AF复用开漏输出 */
	I2C_GPIO_Config.Pull 	 = GPIO_NOPULL;																	/* 不启用内部上下拉 */
	I2C_GPIO_Config.Speed  = GPIO_SPEED_FREQ_HIGH;												/* IO口速度为高速 */
	HAL_GPIO_Init(BSP_I2C1_GPIO_PORT, &I2C_GPIO_Config);									/* 初始化PB6和PB7 */
	
	/* I2C1初始化设置 */
	I2C1_Handle.Instance 				 		 = I2C1;															/* 配置I2C1外设参数 */
	I2C1_Handle.Init.ClockSpeed  		 = BSP_I2C1_CLOCK_HZ;									/* SCL时钟频率：100kHz */
	I2C1_Handle.Init.DutyCycle   		 = I2C_DUTYCYCLE_2;										/* 标准模式下使用此配置 */
	I2C1_Handle.Init.OwnAddress1 		 = 0;																	/* 本机地址：当前作为主机使用，不填写传感器地址 */
	I2C1_Handle.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;						/* 使用7位设备地址 */
	I2C1_Handle.Init.OwnAddress2		 = 0;																	/* 不启用双地址 */
	I2C1_Handle.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;						/* 不启用双地址 */
	I2C1_Handle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;						/* 不响应广播地址 */
	I2C1_Handle.Init.NoStretchMode	 = I2C_NOSTRETCH_DISABLE;							/* 不使用时钟延展 */
	if(HAL_I2C_Init(&I2C1_Handle) != HAL_OK)															/* 初始化I2C1 */
		Error_Handler();
}



/**********************************************************
* @funcName ：MY_I2C1_CheckDevice
* @brief    ：检测I2C1设备是否应答
* @param    ：address 					--- 未左移的7位设备地址
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_I2C1_CheckDevice(uint8_t address)
{
	/* 限制为7位地址 */
	if(address > 0x7F){
		return HAL_ERROR;
	}
	
	/*
	 *STM32F1 HAL接口要求将7位地址左移1位。
	 *最多尝试3次，Timeout参数为20ms。
   */
	return HAL_I2C_IsDeviceReady(&I2C1_Handle, (uint16_t)(address << 1), 
															 BSP_I2C1_CHECK_TRIALS, BSP_I2C1_TIMEOUT_MS);
}



/**********************************************************
* @funcName ：MY_I2C1_WriteMemoryByte
* @brief    ：向指定内部地址发送一个待写入字节
* @param    ：address 					--- 未左移的7位设备地址
*							memory_address		--- 8位内部存储地址
*							value							--- 要写入的数据
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：返回HAL_OK只表示本次通信成功
*							E2PROM内部写入完成还需要等待
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_I2C1_WriteMemoryByte(uint8_t address, uint8_t memory_address, uint8_t value)
{
	if(address > 0x7F){
		return HAL_ERROR;
	}
	
	return HAL_I2C_Mem_Write(&I2C1_Handle, 
													 (uint16_t)(address << 1), memory_address, 
													 I2C_MEMADD_SIZE_8BIT, &value, 1, BSP_I2C1_TIMEOUT_MS);
}



/**********************************************************
* @funcName ：MY_I2C1_ReadMemoryByte
* @brief    ：从指定内部地址读取一个字节
* @param    ：address 					--- 未左移的7位设备地址
*							memory_address		--- 8位内部存储地址
*							value							--- 要读取的数据
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_I2C1_ReadMemoryByte(uint8_t address, uint8_t memory_address, uint8_t *value)
{
	if((address > 0x7F) || (value == NULL)){
		return HAL_ERROR;
	}
	
	return HAL_I2C_Mem_Read(&I2C1_Handle, 
													 (uint16_t)(address << 1), memory_address, 
													 I2C_MEMADD_SIZE_8BIT, value, 1, BSP_I2C1_TIMEOUT_MS);
}

/**********************************************************
* @funcName ：MY_I2C2_Init
* @brief    ：初始化I2C2及其GPIO
* @param    ：void
* @retval   ：void
* @details  ：PB10 -> I2C2_SCL
*							PB11 -> I2C2_SDA
*							通信数率100kHz，7位地址模式
* @fn       ：
************************************************************/
void MY_I2C2_Init(void)
{
	GPIO_InitTypeDef I2C_GPIO_Config = {0};										/* I2C的GPIO端口配置 */
	
	 
	/* 时钟使能			GPIOB/I2C2 */
	__HAL_RCC_GPIOB_CLK_ENABLE();															/* 使能PB端口时钟 */
	__HAL_RCC_I2C2_CLK_ENABLE();															/* 使能I2C2端口时钟 */
	
	
	
	/* I2C2引脚配置 	PB10/PB11 */
	I2C_GPIO_Config.Pin 	 = BSP_I2C2_SCL_PIN | BSP_I2C2_SDA_PIN;				/* PB10/11端口配置 */
	I2C_GPIO_Config.Mode 	 = GPIO_MODE_AF_OD;														/* AF复用开漏输出 */
	I2C_GPIO_Config.Pull 	 = GPIO_NOPULL;																/* 不启用内部上下拉 */
	I2C_GPIO_Config.Speed  = GPIO_SPEED_FREQ_HIGH;											/* IO口速度为高速 */
	HAL_GPIO_Init(BSP_I2C2_GPIO_PORT, &I2C_GPIO_Config);								/* 初始化PB10和PB11 */
	
	
	
	/* I2C2初始化设置 */
	I2C2_Handle.Instance 				 		 = I2C2;														/* 配置I2C2外设参数 */
	I2C2_Handle.Init.ClockSpeed  		 = BSP_I2C2_CLOCK_HZ;								/* SCL时钟频率：100kHz */
	I2C2_Handle.Init.DutyCycle   		 = I2C_DUTYCYCLE_2;									/* 标准模式下使用此配置 */
	I2C2_Handle.Init.OwnAddress1 		 = 0;																/* 本机地址：当前作为主机使用，不填写传感器地址 */
	I2C2_Handle.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;					/* 使用7位设备地址 */
	I2C2_Handle.Init.OwnAddress2		 = 0;																/* 不启用双地址 */
	I2C2_Handle.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;					/* 不启用双地址 */
	I2C2_Handle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;					/* 不响应广播地址 */
	I2C2_Handle.Init.NoStretchMode	 = I2C_NOSTRETCH_DISABLE;						/* 不使用时钟延展 */
	if(HAL_I2C_Init(&I2C2_Handle) != HAL_OK)														/* 初始化I2C2 */
		Error_Handler();
}



/**********************************************************
* @funcName ：MY_I2C2_CheckDevice
* @brief    ：检测I2C设备是否应答
* @param    ：address 					--- 未左移的7位设备地址
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
*							HAL_OK: 发送成功
*							其他值：发送失败、忙或超时
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_I2C2_CheckDevice(uint8_t address)
{
	/* 限制为7位地址 */
	if(address > 0x7F){
		return HAL_ERROR;
	}
	
	/*
	 *STM32F1 HAL接口要求将7位地址左移1位。
	 *最多尝试3次，Timeout参数为20ms。
   */
	return HAL_I2C_IsDeviceReady(&I2C2_Handle, (uint16_t)(address << 1), 
															 BSP_I2C2_CHECK_TRIALS, BSP_I2C2_TIMEOUT_MS);
}



/**********************************************************
* @funcName ：MY_I2C2_Transmit
* @brief    ：通过I2C2向指定设备发送数据
* @param    ：address 					--- 未左移的7位设备地址
*							data 							--- 待发送数据的首地址
*							size 							--- 待发送数据的字节数
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_I2C2_Transmit(uint8_t address, uint8_t *data, uint16_t size)
{
	/* 检查参数是否正确 */
	if((address > 0x7F) || (data == NULL) || (size == 0)){
		return HAL_ERROR;
	}
	
	/* HAL接口要求7位设备地址左移1位 */
	return HAL_I2C_Master_Transmit(&I2C2_Handle, (uint16_t)(address << 1), data, size, BSP_I2C2_TIMEOUT_MS);
}



/**********************************************************
* @funcName ：MY_I2C2_Receive
* @brief    ：通过I2C2向指定设备接收数据
* @param    ：address 					--- 未左移的7位设备地址
*							data 							--- 接收数据的首地址
*							size 							--- 接收数据的字节数
* @retval   ：HAL_StatusTypeDef --- HAL执行状态
* @details  ：
* @fn       ：
************************************************************/
HAL_StatusTypeDef MY_I2C2_Receive(uint8_t address, uint8_t *data, uint16_t size)
{
	/* 检查参数是否正确 */
	if((address > 0x7F) || (data == NULL) || (size == 0)){
		return HAL_ERROR;
	}
	
	/* HAL接口要求7位设备地址左移1位 */
	return HAL_I2C_Master_Receive(&I2C2_Handle, (uint16_t)(address << 1), data, size, BSP_I2C2_TIMEOUT_MS);
}


