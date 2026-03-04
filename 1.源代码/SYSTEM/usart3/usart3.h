#ifndef __USART3_H
#define __USART3_H

#include "stm32f10x.h"                  // Device header
#include "oled.h"
#include "usart.h"

// 串口核心宏定义（仅保留一份，无重复）
#define USART_REC_LEN   200  	// 最大接收字节数（≥100）
#define EN_USART1_RX    1		// 使能串口1接收

// 串口接收缓冲区声明（供中断使用）
extern char USART_RX_BUF[USART_REC_LEN];
extern u16 USART_RX_STA;         	// 接收状态标记	
extern char rxdatabufer;
extern u16 point1;

void USART3_Config(void); //串口 3 初始化
void USART3_SendChar (uint8_t ch);
void USART3_Printf(const char *format,...);
void uart3_init(u32 bound);
void USART3_IRQHandler(void);                	//串口3中断服务程序
u8 Hand(char *a);                   			// 串口命令识别函数（保留原功能）
void CLR_Buf(void);                             // 串口缓存清理（保留原功能)
	
#endif


