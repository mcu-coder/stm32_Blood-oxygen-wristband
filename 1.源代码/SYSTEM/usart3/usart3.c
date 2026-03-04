#include "sys.h"
#include "usart.h"	
#include "GPS.h"  // 新增：包含GPS模块头文件，使用GPS_Data和宏定义
#include "usart3.h"	
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

char rxdatabufer;
u16 point1 = 0;

#if SYSTEM_SUPPORT_UCOS
#include "includes.h"					//ucos 使用	  
#endif 

//////////////////////////////////////////////////////////////////

// USART3发送单个字符
void USART3_SendChar (uint8_t ch)
{
	// 等待发送寄存器空
	while((USART3->SR & USART_SR_TXE)==0);
	USART3->DR = ch;
}

// USART3专用打印函数
void USART3_Printf(const char *format,...)
{
	char buf[256];
	va_list args;
	va_start (args, format );
	
	// 格式化字符串到缓存区
	vsnprintf (buf , sizeof(buf), format, args);
	
	// 逐个字符发送
	for(uint16_t i=0; i < strlen(buf); i++)
	{
		USART3_SendChar(buf[i]);
	}
	va_end (args );
}



// 串口3中断服务程序
// 注意,读取USARTx->SR能避免莫名其妙的错误   	
char USART_RX_BUF[USART_REC_LEN];     // 接收缓冲,最大USART_REC_LEN个字节.
//接收状态
// bit15，	接收完成标志
// bit14，	接收到0x0d
// bit13~0  接收到的有效字节数目
u16 USART_RX_STA=0;       //接收状态标记	  

/****************************************************************************

描述：usart3 初始化 
   PB10： USART3_TX
   PB11： USART3_RX

参数：bound 波特率

返回: none

****************************************************************************/

  
void uart3_init(u32 bound)
{
    //GPIO端口设置
    GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	// 使能 GPIOB时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);	// 使能 USART3串口
     //USART3_TX   PB.10
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; //PA.10
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOB, &GPIO_InitStructure);
   
    //USART3_RX	  PB.11
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOB, &GPIO_InitStructure);  

   //Usart3 NVIC 配置
    NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=3 ;//抢占优先级3
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;		//子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
  
   //USART 初始化设置
	USART_InitStructure.USART_BaudRate = bound;	//一般设置为9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b; //字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1; //一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;	//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; //无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(USART3, &USART_InitStructure); 		// 初始化串口
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE); 	// 开启中断
    USART_Cmd(USART3, ENABLE);                     	// 使能串口 

	CLR_Buf();		  // 清空串口接收缓存
	GPS_ClearBuffer();// 清空GPS模块缓冲区
}

void USART3_IRQHandler(void)                
{
	u8 Res;
#ifdef OS_TICKS_PER_SEC	 	
	OSIntEnter();    
#endif
	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET) 
	{
		Res = USART_ReceiveData(USART3); // 读取接收到的数据
	
		if(Res == '$')
		{
			point1 = 0;	// 遇到$（NMEA帧头），重置接收指针
		}
		
		if(point1 < USART_REC_LEN)
		{
			USART_RX_BUF[point1] = Res;
			point1++;
		}

		// 修正：兼容$GPRMC/$GNRMC帧，容错性更强
		if(USART_RX_BUF[0] == '$' && point1>=6)		
		{
			// 匹配GPRMC/GNRMC（主流RMC帧）
			if((USART_RX_BUF[1] == 'G' && USART_RX_BUF[2] == 'P' && USART_RX_BUF[3] == 'R' && USART_RX_BUF[4] == 'M' && USART_RX_BUF[5] == 'C') ||
			   (USART_RX_BUF[1] == 'G' && USART_RX_BUF[2] == 'N' && USART_RX_BUF[3] == 'R' && USART_RX_BUF[4] == 'M' && USART_RX_BUF[5] == 'C'))
			{
				// 帧尾判断：\n 或 \r\n（兼容不同GPS模块）
				if(Res == '\n' || (point1>=2 && USART_RX_BUF[point1-2] == '\r' && USART_RX_BUF[point1-1] == '\n'))	
				{
					// 安全拷贝GPS数据到缓冲区，防止溢出
					int copy_len = point1;
					if(copy_len > GPS_Buffer_Length - 1) copy_len = GPS_Buffer_Length - 1;
					memcpy(GPS_Data.GPS_Buffer, USART_RX_BUF, copy_len);
					GPS_Data.GPS_Buffer[copy_len] = '\0'; // 字符串结束符
					GPS_Data.isGetData = true; // 置位：触发解析
					point1 = 0;	
					CLR_Buf(); // 清空串口3接收缓存，避免残留
				}	
			}
		}
	
		if(point1 >= USART_REC_LEN)
		{
			point1 = 0; // 溢出重置，避免数据错乱
		}	
	} 
#ifdef OS_TICKS_PER_SEC	 	
	OSIntExit();  											 
#endif
}

u8 Hand(char *a)                   // 串口命令识别函数
{ 
    if(strstr(USART_RX_BUF,a)!=NULL)
	    return 1;
	else
		return 0;
}

void CLR_Buf(void)                           // 串口缓存清理（保留原功能）
{
	memset(USART_RX_BUF, 0, USART_REC_LEN);  //清空串口接收缓存
    point1 = 0;                    
}



