/***************STM32F103C8T6**********************
 * 文件名  ：usart.c
 * 描述    ：USART1底层驱动（移除fputc，新增自定义打印函数）
 * 硬件连接：------------------------
 *          | PA9  - USART1(Tx)      |
 *          | PA10 - USART1(Rx)      |
 *           ------------------------
 * 库版本  ：ST3.0.0
********************LIGEN*************************/
#include "usart.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// 补充类型定义（避免未定义）
#ifndef __TYPE_DEF_H
#define __TYPE_DEF_H
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#endif

void USART1_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    /* 使能 USART1 时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE); 

    /* USART1 使用IO端口配置 */    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; //复用推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);    
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;	//浮空输入
    GPIO_Init(GPIOA, &GPIO_InitStructure);   //初始化GPIOA
	  
    /* USART1 工作模式配置 */
    USART_InitStructure.USART_BaudRate = 115200;	//波特率设置：115200
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//数据位数设置：8位
    USART_InitStructure.USART_StopBits = USART_StopBits_1; 	//停止位设置：1位
    USART_InitStructure.USART_Parity = USART_Parity_No ;  //是否奇偶校验：无
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;	//硬件流控制模式设置：没有使能
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;//接收与发送都使能
    USART_Init(USART1, &USART_InitStructure);  //初始化USART1
    USART_Cmd(USART1, ENABLE);// USART1使能
}

// 新增：串口1发送单个字符
void USART1_SendChar(u8 ch)
{
    while (!(USART1->SR & USART_FLAG_TXE)); // 等待发送寄存器空
    USART1->DR = ch;
}

// 新增：串口1发送字符串
void USART1_SendStr(char *str)
{
    while (*str != '\0')
    {
        USART1_SendChar((u8)*str);
        str++;
    }
}

// 新增：串口1格式化打印（替代printf，支持可变参数）
void USART1_Printf(const char *format, ...)
{
    va_list args;
    char buf[256] = {0}; // 临时缓冲区，可根据需求调整大小

    // 解析可变参数，格式化到缓冲区
    va_start(args, format);
    vsnprintf(buf, sizeof(buf)-1, format, args);
    va_end(args);

    // 发送格式化后的字符串
    USART1_SendStr(buf);
}



