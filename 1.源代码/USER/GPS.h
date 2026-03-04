#ifndef __GPS_H
#define __GPS_H
#include "stm32f10x.h"
#include "sys.h"
#include "oled.h"
#include "delay.h"  // 仅保留必要头文件
#include <string.h>
#include <stdio.h>


#define true 1
#define false 0
// 宏定义（唯一来源，供所有模块使用）
#define GPS_Buffer_Length 100    // GPS原始数据缓冲区长度
#define UTCTime_Length 10        // UTC时间缓冲区长度
#define latitude_Length 10       // 纬度缓冲区长度
#define N_S_Length 2             // 南北半球缓冲区长度
#define longitude_Length 11      // 经度缓冲区长度
#define E_W_Length 2             // 东西半球缓冲区长度

// GPS数据结构体（唯一有效结构体）
typedef struct 
{
   char GPS_Buffer[GPS_Buffer_Length]; // GPS原始数据缓冲区
    char UTCTime[10];                   // UTC时间
    char latitude[15];                  // 纬度（NMEA格式）
    char N_S[3];                        // 南北半球（N/S）
    char longitude[15];                 // 经度（NMEA格式）
    char E_W[3];                        // 东西半球（E/W）
    u8 isGetData;                       // 是否接收到GPS数据
    u8 isParseData;                     // 是否解析完成
    u8 isUsefull;                       // 数据是否有效（定位成功）
} GPS_DataTypeDef;

extern GPS_DataTypeDef GPS_Data;
extern char lat_str[10], lon_str[10];  // 经纬度数值字符串
extern unsigned char N_S[2], E_W[2];   // 半球符号（备用）

// 函数声明
void GPS_Init(void);
void GPS_ParseBuffer(void);
void GPS_PrintAndDisplay(void);
void GPS_ClearBuffer(void);
void GPS_ErrorLog(int num);
char* GPS_GetLatStr(void);
char* GPS_GetLonStr(void);

#endif

