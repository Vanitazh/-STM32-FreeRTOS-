#include <stdio.h>
#include "time.h"

/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\time.c
*              .\Drivers\BSP\Inc\time.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-15
* @brief     ： 基本定时器中断练习代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



uint32_t FreeRTOSRunTimeTicks;
/**********************************************************
* @funcName ：ConfigureTimeForRunTimeStats
* @brief    ：FreeRTOS任务运行时间统计的时基定时器初始化
* @param    ：void
* @retval   ：void
* @details  ：使用的时基定时器是定时器6
* @fn       ：
************************************************************/
void ConfigureTimeForRunTimeStats(void)
{
	TIM6_Init(10-1, 72-1);			/* 100倍的系统时间节拍 */
	FreeRTOSRunTimeTicks = 0;
}



/****************   TIMx结构体配置	 ****************/
TIM_HandleTypeDef TIM6_Handler = {0};								 /* TIM6配置结构体 */
TIM_HandleTypeDef TIM7_Handler = {0};								 /* TIM7配置结构体 */

/****************************************************/

/**********************************************************
* @funcName ：TIM6_Init
* @brief    ：对定时器6进行初始化设置
* @param    ：uint16_t arr (重载值)
* @param    ：uint16_t psc (预分频值)
* @retval   ：void
* @details  ：
* @fn       ：定时器6抢占优先级4，子优先级0
************************************************************/
void TIM6_Init(uint16_t arr, uint16_t psc)
{
	/* TIM6初始化设置 */
	TIM6_Handler.Instance 				= TIM6;											/* TIM6寄存器基地址 */
	TIM6_Handler.Init.Period  		= arr;											/* 重装载值(TIMx_ARR寄存器) */
	TIM6_Handler.Init.Prescaler		= psc;											/* 分频值(TIMx_PSC寄存器) */	
	HAL_TIM_Base_Init(&TIM6_Handler);													/* 初始化TIM6 */
	
	HAL_TIM_Base_Start_IT(&TIM6_Handler);											/* 使能定时器6和定时器更新中断 */
}



/**********************************************************
* @funcName ：TIM7_Init
* @brief    ：对定时器7进行初始化设置
* @param    ：uint16_t arr (重载值)
* @param    ：uint16_t psc (预分频值)
* @retval   ：void
* @details  ：
* @fn       ：定时器7抢占优先级6，子优先级0
************************************************************/
void TIM7_Init(uint16_t arr, uint16_t psc)
{
	/* TIM7初始化设置 */
	TIM7_Handler.Instance 				= TIM7;											/* TIM7寄存器基地址 */
	TIM7_Handler.Init.Period  		= arr;											/* 重装载值(TIMx_ARR寄存器) */
	TIM7_Handler.Init.Prescaler		= psc;											/* 分频值(TIMx_PSC寄存器) */	
	HAL_TIM_Base_Init(&TIM7_Handler);													/* 初始化TIM7 */
	
	HAL_TIM_Base_Start_IT(&TIM7_Handler);											/* 使能定时器7和定时器更新中断 */
}



/**********************************************************
* @funcName ：HAL_TIM_Base_MspInit
* @brief    ：定时器底层驱动，开启时钟，设置中断优先级
							此函数会被HAL_TIM_Base_Start_IT()函数调用
* @param    ：TIM_HandleTypeDef* htim (结构体指针)
* @retval   ：void
* @details  ：
* @fn       ：定时器6抢占优先级4，子优先级0
							定时器7抢占优先级6，子优先级0
************************************************************/
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef * htim)
{
	if(htim->Instance == TIM6){
		/* TIM6时钟使能 */
		__HAL_RCC_TIM6_CLK_ENABLE();
		
		/* NVIC配置 选择TIM6中断 */
		HAL_NVIC_SetPriority(TIM6_IRQn, 4, 0);									/* 抢占优先级=5，子优先级=0 */
		HAL_NVIC_EnableIRQ(TIM6_IRQn);													/* IRQ通道使能 */
	}
	
	if(htim->Instance == TIM7){
		/* TIM7时钟使能 */
		__HAL_RCC_TIM7_CLK_ENABLE();
		
		/* NVIC配置 选择TIM7中断 */
		HAL_NVIC_SetPriority(TIM7_IRQn, 6, 0);									/* 抢占优先级=6，子优先级=0 */
		HAL_NVIC_EnableIRQ(TIM7_IRQn);													/* IRQ通道使能 */
	}
}



/**********************************************************
* @funcName ：TIM6_IRQHandler
* @brief    ：定时器6的中断服务函数
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void TIM6_IRQHandler(void)
{
	HAL_TIM_IRQHandler(&TIM6_Handler);												/* 定时器回调函数 */
}



/**********************************************************
* @funcName ：TIM7_IRQHandler
* @brief    ：定时器7的中断服务函数
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void TIM7_IRQHandler(void)
{
	HAL_TIM_IRQHandler(&TIM7_Handler);												/* 定时器回调函数 */
}



/**********************************************************
* @funcName ：HAL_TIM_PeriodElapsedCallback
* @brief    ：中断回调函数
							定时器中断服务函数调用
* @param    ：TIM_HandleTypeDef* htim (结构体指针)
* @retval   ：void
* @details  ：
* @fn       ：定时器6抢占优先级4，子优先级0
							定时器7抢占优先级6，子优先级0
************************************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM6){
		FreeRTOSRunTimeTicks++;
	}else if(htim->Instance == TIM7){
		printf("TIM7优先级为6的正在运行！！！！！\r\n");
	}
}


