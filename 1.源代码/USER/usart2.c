#include <stm32f10x.h>
#include <stdio.h>
#include "usart2.h"

char Usart2RecBuf[USART2_RXBUFF_SIZE];//串口2接收数据缓存
unsigned int RxCounter2 = 0;   //串口2收到数据标志位

//////////////////////////////////////////////////////////////////
//加入以下代码,支持printf函数,而不需要选择use MicroLIB	  
#if 1
#pragma import(__use_no_semihosting)             
//标准库需要的支持函数                 
struct __FILE 
{ 
	int handle; 

}; 

FILE __stdout;       
//定义_sys_exit()以避免使用半主机模式    
void _sys_exit(int x) 
{ 
	x = x; 
} 

//重定义fputc函数 
int fputc(int ch, FILE *f)
{      
	while((USART2->SR&0X40)==0);//循环发送,直到发送完毕   
    USART2->DR = (u8) ch;      
	return ch;
}

#endif



/****************************************************************************

描述：Usart2 初始化 
   PA2： USART2_TX
   PA3:  USART2_RX

参数：bound 波特率

返回: none

****************************************************************************/

void uart2_Init(u32 bound)
{
    //GPIO端口设置
  GPIO_InitTypeDef GPIO_InitStructure;
  USART_InitTypeDef USART_InitStructure;
  NVIC_InitTypeDef NVIC_InitStructure;	 
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_AFIO, ENABLE);
	
	USART_DeInit(USART2);  
 
     //USART2_TX   PA.2
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
   
    //USART2_RX	  PA.3
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOA, &GPIO_InitStructure);  

   //Usart2 NVIC 配置
  NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		

  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;	//IRQ通道使能
  NVIC_Init(&NVIC_InitStructure);	//根据NVIC_InitStruct中指定的参数初始化外设NVIC寄存器USART2
  
   //USART 初始化设置
  USART_InitStructure.USART_BaudRate = bound;//一般设置为9600;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

  USART_Init(USART2, &USART_InitStructure);
   

  USART_Init(USART2, &USART_InitStructure);     //初始化串口2
  USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//开启串口2接受中断
  USART_ITConfig(USART2, USART_IT_IDLE, DISABLE);//使能串口2总线空闲中断/
  USART_Cmd(USART2, ENABLE);                    //使能串口2 
}


u8 gsm_rev_start = 0;     //接收开始标志
u8 gsm_rev_okflag = 0;      //gsm处理标志

void USART2_IRQHandler(void)                 
{
	  u8 ch;
		if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)  
		{
			  ch = USART_ReceiveData(USART2); // 仅读取一次
			  
			  if(RxCounter2 >= USART2_RXBUFF_SIZE) RxCounter2 = 0;
			  Usart2RecBuf[RxCounter2++] = ch; // 存入缓冲区
			  
			  // 原有GSM接收逻辑修正
			  if ((ch == 'O') && (gsm_rev_okflag == 0))  
				{
					gsm_rev_start = 1;
				}
				
				if (gsm_rev_start)
				{
					if (ch == 'K')
					{
						gsm_rev_okflag = 1;
						gsm_rev_start = 0;
					}
				} 
		} 
		if(USART_GetFlagStatus(USART2,USART_FLAG_ORE) == SET)
		 {
				 USART_ClearFlag(USART2,USART_FLAG_ORE);
		 }
		 USART_ClearITPendingBit(USART2, USART_IT_RXNE);
} 

void uart2_SendStr(char*SendBuf)//串口2打印数据
{
	while(*SendBuf)
	{
	  while((USART2->SR&0X40)==0);//等待发送完成 
		USART2->DR = (u8) *SendBuf; 
		SendBuf++;
	}
}

void uart2_send(unsigned char *bufs,unsigned char len)
{
		while (len--)
		{
				while((USART2->SR&0X40)==0);//等待发送完成 
				USART2->DR = (u8) *bufs; 
				bufs ++;
		}
}
