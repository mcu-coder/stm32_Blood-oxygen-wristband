#ifndef __USART1_H
#define	__USART1_H

#include "stm32f10x.h"
#include <stdio.h>

void USART1_Config(void);
int fputc(int ch, FILE *f);
void USART1_printf(USART_TypeDef* USARTx, uint8_t *Data,...);
void USART1_SendChar(u8 ch);
void USART1_SendStr(char *str);
void USART1_Printf(const char *format, ...);

#endif /* __USART1_H */



