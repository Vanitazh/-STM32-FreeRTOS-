#include "app_fault.h"
#include "dc_motor.h"
#include "led.h"
#include "buzzer.h"



/**
******************************************************************************
* @file      ：.\Drivers\BSP\Src\app_fault.c
*              .\Drivers\BSP\inc\app_fault.h
* @author    ：Chisa
* @version   ：V1.0
* @date      ：2026-11-20
* @brief     ：严重故障记录与FreeRTOS钩子处理
******************************************************************************
* @attention
*   我的GitHub   ：https://github.com/XR-bin
*   我的gitee    ：https://gitee.com/xrbin
*   我的leetcode ：https://leetcode.cn/u/xrbin/
******************************************************************************
*/



/**************************************************************************/
/* 故障调试变量：在头文件中声明，供调试观察 */

/* 供调试器观察，复位后恢复为无故障 */
volatile app_fault_code_t g_app_fault_code = APP_FAULT_NONE;

/* 保存内核报告的栈溢出任务句柄 */
TaskHandle_t volatile g_app_fault_task = NULL;


/**************************************************************************/



/**********************************************************
* @funcName ：APP_FatalStop
* @brief    ：记录严重故障并停止程序执行
* @param    ：code --- 严重故障编号
* @retval   ：void
* @details  ：调用前，LED、电机和蜂鸣器必须已经初始化
*							不打印、不延时、不刷新OLED
* @fn       ：
************************************************************/
void APP_FatalStop(app_fault_code_t code)
{
	/* 关闭普通中断响应，阻止任务继续改变输出 */
	__disable_irq();
	
	/* 保存原因，供J-Link观察 */
	g_app_fault_code = code;
	
	/* 严重故障时停止电机，并关闭声音输出 */
	MY_DC_SetDuty(0);
	MY_BUZZER_Off();
	/* LED3常亮，表示程序已进入严重故障停机 */
	LED3_ON;
	
	/* 保留故障现场，等待调试或复位 */
	while(1){
		__NOP();
	}
}



/**********************************************************
* @funcName ：vApplicationMallocFailedHook
* @brief    ：FreeRTOS动态内存分配失败时自动调用
* @param    ：void
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void vApplicationMallocFailedHook(void)
{
	APP_FatalStop(APP_FAULT_MALLOC);
}



/**********************************************************
* @funcName ：vApplicationStackOverflowHook
* @brief    ：FreeRTOS检测到任务栈溢出时自动调用
* @param    ：xTask 		 --- 内核报告的故障任务句柄
*							pcTaskName --- 内核提供的任务名称指针
* @retval   ：void
* @details  ：
* @fn       ：
************************************************************/
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
	/* 可能存在内存损坏，不读取或打印任务名称 */
	(void)pcTaskName;
	
	/* 保存任务句柄，不通过该句柄继续查询任务 */
	g_app_fault_task = xTask;
	
	APP_FatalStop(APP_FAULT_STACK_OVERFLOW);
}


