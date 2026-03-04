#ifndef __usart2_H
#define __usart2_H	 
#include "stm32f10x.h"

#define USART2_RXBUFF_SIZE   48 


extern unsigned int RxCounter2;          //外部声明，其他文件可以调用该变量
extern char Usart2RecBuf[USART2_RXBUFF_SIZE]; //外部声明，其他文件可以调用该变量

extern u8 gsm_rev_start;
extern u8 gsm_rev_okflag;      //gsm处理标志

void uart2_Init(u32 bound);
void uart2_SendStr(char*SendBuf);		// 串口2发送字符串函数
void uart2_send(unsigned char *bufs,unsigned char len);	// 串口2发送指定长度数据的函数
		 				    
#endif
