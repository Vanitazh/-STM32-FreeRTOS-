#ifndef _APP_FAULT_H_
#define _APP_FAULT_H_

/****************   外部头文件声明   ****************/
#include "FreeRTOS.h"
#include "task.h"

/******************    枚举定义    ******************/

/* 严重故障编号 */
typedef enum{
	APP_FAULT_NONE = 0,							  /* 0；没有记录到严重故障 */
	APP_FAULT_QUEUE_CREATE,       	  /* 1：传感器队列创建失败 */
	APP_FAULT_START_TASK_CREATE,  	  /* 2：启动任务创建失败 */
	APP_FAULT_TASK1_CREATE,       	  /* 3：Task1创建失败 */
	APP_FAULT_TASK2_CREATE,       		/* 4：Task2创建失败 */
	APP_FAULT_SCHEDULER_START,    		/* 5：调度器启动后异常返回 */
	APP_FAULT_MALLOC,             		/* 6：FreeRTOS动态内存分配失败 */
	APP_FAULT_STACK_OVERFLOW      		/* 7：检测到任务栈溢出 */
}app_fault_code_t;

/*****************   调试变量声明   *****************/

/* 供J-Link观察的故障编号 */
extern volatile app_fault_code_t g_app_fault_code;

/* 栈溢出钩子报告的任务句柄，仅用于调试观察 */
extern TaskHandle_t volatile g_app_fault_task;

/****************    函数外部声明    ****************/
void APP_FatalStop(app_fault_code_t code);

#endif


