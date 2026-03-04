#include "flash.h"


////FLASH写入数据
#include "stm32f10x_flash.h"


// 写入多个数据到 Flash
void FLASH_WriteArray(u32 startAddr, u16 *data, u16 length)
{
    FLASH_Unlock();
    FLASH_ClearFlag(FLASH_FLAG_BSY|FLASH_FLAG_EOP|FLASH_FLAG_PGERR|FLASH_FLAG_WRPRTERR);
    FLASH_ErasePage(startAddr); // 擦除整个页
    
    for (u16 i = 0; i < length; i++)
    {
        FLASH_ProgramHalfWord(startAddr + i * 2, data[i]);
    }
    
    FLASH_ClearFlag(FLASH_FLAG_BSY|FLASH_FLAG_EOP|FLASH_FLAG_PGERR|FLASH_FLAG_WRPRTERR);
    FLASH_Lock();
}
// 从 Flash 读取多个数据
void FLASH_ReadArray(u32 startAddr, u16 *data, u16 length)
{
    for (u16 i = 0; i < length; i++)
    {
        data[i] = *(u16*)(startAddr + i * 2);
    }
}
