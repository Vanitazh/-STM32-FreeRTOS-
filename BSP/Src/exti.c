#include "exti.h"
#include "key.h"

/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\exti.c
*              .\Drivers\BSP\Inc\exti.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-10-14
* @brief     ：按键驱动配置代码
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**********************************************************
* @funcName ：HAL_GPIO_EXTI_Callback
* @brief    ：中断服务程序中需要做的事情
							在HAL库中所有的外部中断服务函数都会调用此函数
* @param    ：uint16_t GPIO_Pin（中断引脚号）
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
//	if(GPIO_Pin == KEY3_Pin){
//		BaseType_t ResumeISRreturn = pdFALSE;										/* 声明返回值为不需要进行任务切换 */

//		ResumeISRreturn = xTaskResumeFromISR(Task1_Handler);		/* 中断恢复函数的值赋给返回值 */
//		portYIELD_FROM_ISR(ResumeISRreturn);										/* 任务恢复后进行任务切换 */
//	}
}

