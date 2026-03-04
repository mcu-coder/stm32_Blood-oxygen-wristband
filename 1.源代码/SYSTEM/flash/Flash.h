#ifndef __FLASH_H
#define __FLASH_H 			   

#include "stm32f10x.h"                  // Device header
 

//void FLASH_W(u32 add,u16 dat);

//u16 FLASH_R(u32 add);
void FLASH_WriteArray(u32 startAddr, u16 *data, u16 length);
void FLASH_ReadArray(u32 startAddr, u16 *data, u16 length);

#endif




