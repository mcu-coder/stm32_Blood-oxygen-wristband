#include "stm32f10x.h"
#include "led.h"			// LED驱动头文件
#include "GPS.h"			// GPS模块（定位/经纬度）驱动头文件
#include "beep.h"			// 蜂鸣器驱动头文件
#include "usart2.h" 		// 串口2（蓝牙通信）驱动头文件
#include "usart3.h" 		// 串口3 驱动头文件
#include "delay.h"  		// 延时函数头文件
#include "max30102_read.h"  //MAX30102心率血氧 驱动模块
#include "ds18b20.h"		// DS18B20 温度 驱动头文件
#include "adxl345.h"		// ADXl345（姿态/跌倒检测）驱动头文件
#include "oled.h"   		// OLED显示屏驱动头文件
#include "key.h"			// 按键驱动头文件
#include "Modules.h"		// 模块相关结构体定义头文件
#include "TIM2.h"			// 定时器2（定时中断）驱动头文件
#include "MyRTC.h"  		// RTC实时时钟驱动头文件
#include "flash.h"  		// FLASH存储（阈值/时间）头文件
#include "myiic.h"
#include "iic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
 


#define KEY_Long1	11 
#define KEY_1	1
#define KEY_2	2
#define KEY_3	3
#define KEY_4	4
#define FLASH_START_ADDR	0x0801f000

extern char lat_str[10], lon_str[10];
extern unsigned char N_S[2], E_W[2];
// 传感器数据结构体变量
SensorModules sensorData;
// 传感器阈值结构体变量
SensorThresholdValue Sensorthreshold = {50,120,90,100,120,360};
// 驱动器状态结构体变量
DriveModules driveData;

uint8_t mode = 1; // 系统模式: 1自动 2手动 3设置
u8 dakai;
u8 Flag_dakai;
u8 Flag_setTime = 0;
u16 bushu = 0;
u16 mileage_bushu = 0;
u16 bu_long = 0;
u16 max=999,min=1;
// 时间设置临时变量
uint16_t tempTime[6];
uint8_t timeFieldIndex = 0;
uint8_t lastTimeFieldIndex = 0;

u8 sendFlag = 1;
#define STM32_RX2_BUF       Usart2RecBuf 
#define STM32_Rx2Counter    RxCounter2
#define STM32_RX2BUFF_SIZE  USART2_RXBUFF_SIZE


// 系统静态变量
static uint8_t count_a = 1;  // 自动模式按键数
static uint8_t count_m = 1;  // 手动模式按键数
static uint8_t count_s = 1;	 // 设置模式按键数

// 系统模式枚举
enum 
{
    AUTO_MODE = 1,
    MANUAL_MODE,
    SETTINGS_MODE,
    TIME_SET_MODE
} MODE_PAGES;

// 计算星期几的函数（Zeller公式）
uint8_t CalculateWeekday(uint16_t year, uint8_t month, uint8_t day)
{
    if (month < 3)
    {
        month += 12;
        year--;
    }
    
    uint16_t century = year / 100;
    uint16_t year_of_century = year % 100;
    
    // 计算Zeller的h值，范围0-6
    uint8_t h = (day + 13*(month+1)/5 + year_of_century + 
                 year_of_century/4 + century/4 - 2*century) % 7;
    
    // 映射h值到星期几：1-7表示星期一至星期日
    uint8_t weekday = (h + 5) % 7 + 1;
    
    return weekday;
}

// 显示日期和时间到OLED屏幕
void OLED_ShowDateTime(uint16_t *MyRTC_Time, uint8_t dateRow, uint8_t dateCol, uint8_t timeRow, uint8_t timeCol) 
{
    OLED_ShowNum(dateCol, dateRow, MyRTC_Time[0], 4, 16, 1);
    OLED_ShowChar(dateCol + 32, dateRow, '-', 16, 1);
    
    if (MyRTC_Time[1] < 10)
    {
        OLED_ShowChar(dateCol + 40, dateRow, '0', 16, 1);
        OLED_ShowNum(dateCol + 48, dateRow, MyRTC_Time[1], 1, 16, 1);
    }
     
    
    
    
    OLED_ShowChar(timeCol + 16, timeRow, ':', 16, 1);
    
    if (MyRTC_Time[4] < 10)
    {
        OLED_ShowChar(timeCol + 24, timeRow, '0', 16, 1);
        OLED_ShowNum(timeCol + 32, timeRow, MyRTC_Time[4], 1, 16, 1);
    }
    
    
    OLED_ShowChar(timeCol + 40, timeRow, ':', 16, 1);
    
    if (MyRTC_Time[5] < 10)
    {
        OLED_ShowChar(timeCol + 48, timeRow, '0', 16, 1);
        OLED_ShowNum(timeCol + 56, timeRow, MyRTC_Time[5], 1, 16, 1);
    }
     
}


// 显示时间设置光标（增加延迟控制，减缓反显速度）
void ShowCursor(uint8_t fieldIndex, uint8_t lastFieldIndex)
{
    uint8_t cursorPositions[6] = {24, 48, 72, 40, 64, 88};
    uint8_t row;
    
    // 清除旧光标
    if (lastFieldIndex < 3)
    {
        row = 24;
    }
   
    
    OLED_ShowChar(cursorPositions[lastFieldIndex], row, ' ', 16, 1);
    
    // 显示新光标
    if (fieldIndex < 3)
    {
        row = 24;
    }
    
    
    OLED_ShowChar(cursorPositions[fieldIndex], row, '^', 16, 1);
}

// 调整时间字段值
void AdjustTimeField(uint8_t fieldIndex, int8_t direction)
{
    int16_t tempValue;
    
    switch (fieldIndex)
    {
        case 0: // 年
            tempValue = (int16_t)tempTime[0] + direction;
            if (tempValue < 2000) tempValue = 2000;
            if (tempValue > 2099) tempValue = 2099;
            tempTime[0] = (uint16_t)tempValue;
            break;
            
       
    }
}

// 显示自动模式页面1
void OLED_autoPage1(void)
{
    OLED_ShowDateTime(MyRTC_Time, 0, 0, 16, 0);
    OLED_ShowChinese(112, 16, 8, 16, 1); // ℃
    OLED_Refresh();
    
    
    OLED_ShowChinese(112, 32, 14, 16, 1); // 数
	
}

// 传感器数据显示第一页
void SensorDataDisplay1(void)
{
   // 显示温度数据
    OLED_ShowNum(80, 16, sensorData.temp / 10, 2, 16, 1);
    OLED_ShowChar(96, 16, '.', 16, 1);
    OLED_ShowNum(104, 16, sensorData.temp % 10, 1, 16, 1);
    
    
	
	
}

void OLED_autoPage2(void)   //自动模式菜单第二页
{
	
	// 显示 "是否跌倒："
	OLED_ShowChinese(0,0,46,16,1); //是
	OLED_ShowChinese(16,0,47,16,1);//否
	OLED_ShowChinese(32,0,40,16,1); //跌
	OLED_ShowChinese(48,0,41,16,1); //倒
	OLED_ShowChar(64,0,':',16,1);
	
	 
	
}

// 传感器数据显示第二页
void SensorDataDisplay2(void)
{
	// 跌倒检测
	if(FallDetect() ==1)
		{
			OLED_ShowChinese(96, 0, 46, 16, 1); // "是"
			
		}
	 
		
	// 显示经纬度	
	if(GPS_Data.isGetData  == true )
		{
			GPS_ParseBuffer();    	// 解析GPS数据
			GPS_PrintAndDisplay();	// 转换+显示+串口输出
			GPS_ClearBuffer();		// 清理GPS缓冲区

		}		

	
}

// 显示手动模式设置界面1
void OLED_manualPage1(void)
{
		//显示"步数清零"
    OLED_ShowChinese(16, 0, 13, 16, 1); // 步
    OLED_ShowChinese(32, 0, 14, 16, 1); // 数
    OLED_ShowChinese(48, 0, 15, 16, 1); // 清
    OLED_ShowChinese(64, 0, 16, 16, 1); // 零
     
}

// 显示手动模式设置参数界面1
void ManualSettingsDisplay1(void)
{
    if (driveData.LED_Flag)
    {
        OLED_ShowChinese(96, 16, 29, 16, 1); // 开
    }
    
}

// 显示系统阈值设置界面2
void OLED_settingsPage2(void)
{
    OLED_ShowChinese(16, 0, 23, 16, 1); // 体
    OLED_ShowChinese(32, 0, 24, 16, 1); // 温
    OLED_ShowChinese(48, 0, 17, 16, 1); // 上
    OLED_ShowChinese(64, 0, 19, 16, 1); // 限
    OLED_ShowChar(80, 0, ':', 16, 1);
     
}

// 显示阈值设置参数界面2
void SettingsThresholdDisplay2(void)
{
 
OLED_ShowNum(96, 0, Sensorthreshold.tempMax / 10, 2, 16, 1);
OLED_ShowChar(96 + 2*8, 0, '.', 16, 1);  // 2*8：2位整数占16像素（8px/位）
OLED_ShowNum(96 + 3*8, 0, Sensorthreshold.tempMax % 10, 1, 16, 1);
 
}

// 显示系统阈值设置界面1
void OLED_settingsPage1(void)
{
    OLED_ShowChinese(16, 0, 33, 16, 1);//系统时间
    OLED_ShowChinese(32, 0, 34, 16, 1);
    OLED_ShowChinese(48, 0, 27, 16, 1);
    OLED_ShowChinese(64, 0, 28, 16, 1);
    OLED_ShowChar(80, 0, ':', 16, 1);
    OLED_ShowChar(90, 0, 'x', 16, 1);    
    OLED_ShowChar(90 + 8, 0, 'x', 16, 1); 
    OLED_ShowChar(90 + 16, 0, 'x', 16, 1);
    
    
}

// 显示阈值设置参数界面1
void SettingsThresholdDisplay1(void)
{
    OLED_ShowNum(96, 16, Sensorthreshold.hrMax, 3, 16, 1); 
}

// 记录自动模式界面下按KEY2的次数
uint8_t SetAuto(void)
{
    if (KeyNum == KEY_2)
    {
        KeyNum = 0;
        count_a++; 
    }
    
    return count_a;
}

// 记录手动模式界面下按KEY2的次数
uint8_t SetManual(void)
{
    if (KeyNum == KEY_2)
    {
        KeyNum = 0;
        count_m++;
        
        if (count_m == 5)
        {
            OLED_Clear();
        }
       
    }
    
    return count_m;
}

// 记录阈值界面下按KEY2的次数
uint8_t SetSelection(void)
{
    if (KeyNum == KEY_2)
    {
        KeyNum = 0;
        count_s++;
        
        if (count_s == 5)
        {
            OLED_Clear();
        }
       
    }
    
    return count_s;
}

// 显示手动模式界面的选择符号
void OLED_manualOption(uint8_t num)
{
    switch (num)
    {
        case 1:
            OLED_ShowChar(0, 0, '>', 16, 1);
            OLED_ShowChar(0, 16, ' ', 16, 1);
            OLED_ShowChar(0, 32, ' ', 16, 1);
            OLED_ShowChar(0, 48, ' ', 16, 1);
            break;
       
    }
}

// 显示阈值界面的选择符号
void OLED_settingsOption(uint8_t num)
{
    switch (num)
    {
        case 1:
            OLED_ShowChar(0, 0, '>', 16, 1);
            OLED_ShowChar(0, 16, ' ', 16, 1);
            OLED_ShowChar(0, 32, ' ', 16, 1);
            OLED_ShowChar(0, 48, ' ', 16, 1);
            break;
            
        case 2:
            OLED_ShowChar(0, 0, ' ', 16, 1);
            OLED_ShowChar(0, 16, '>', 16, 1);
            OLED_ShowChar(0, 32, ' ', 16, 1);
            OLED_ShowChar(0, 48, ' ', 16, 1);
            break;
        
    }
}

// 自动模式控制函数
void AutoControl(void)
{
    uint16_t temp_int = sensorData.temp / 10;
    uint16_t temp_dec = sensorData.temp % 10;
    float actual_temp = temp_int + temp_dec / 10.0f;
    
    if ((actual_temp > Sensorthreshold.tempMax/10 || actual_temp < Sensorthreshold.tempMin/10) ||
        (sensorData.hrAvg > 0 && (sensorData.hrAvg > Sensorthreshold.hrMax || sensorData.hrAvg < Sensorthreshold.hrMin)) ||
        (sensorData.spo2Avg > 0 && (sensorData.spo2Avg > Sensorthreshold.spo2Max || sensorData.spo2Avg < Sensorthreshold.spo2Min))||FallDetect() == 1)
    {
        driveData.BEEP_Flag = 1;
    }
     
}

// 手动模式控制函数
void ManualControl(uint8_t num)
{
    switch (num)
    {
        case 1:
            if (KeyNum == KEY_3)
            {
                KeyNum = 0;
                sensorData.stepCount = 0;
                bushu = 0;
                mileage_bushu = 0;
            }
            break;
            
       
    }
}

// 控制函数
void Control_Manager(void)
{
    if (driveData.BEEP_Flag)
    {
        BEEP_On();
    }
    else
    {
        BEEP_Off();
    }
    
    
}

// 显示时间设置模式
void OLED_TIME_SET_MODE()
{
    OLED_ShowDateTime(tempTime, 8, 0, 40, 32);
}

// 阈值设置函数
void ThresholdSettings(uint8_t num)
{
    switch (num)
    {
        case 1:
            if (KeyNum == KEY_3)
            {
                KeyNum = 0;
                OLED_Clear();
                Flag_setTime = 1;
                mode = TIME_SET_MODE;
            }
            break;
            
         
    }
       
}

// 时间设置函数
void TimeSettings(void)
{
    if (KeyNum == KEY_2)
    {
        KeyNum = 0;
        lastTimeFieldIndex = timeFieldIndex;
        timeFieldIndex = (timeFieldIndex + 1) % 6;
        ShowCursor(timeFieldIndex, lastTimeFieldIndex);
    }
    
}

void validateAndFixTime() 
{
    bool isValid = true;
    
    if(MyRTC_Time[0]>2035)
			        isValid = false;
    // 检查月份
    if (MyRTC_Time[1] < 1 || MyRTC_Time[1] > 12) 
        isValid = false;
    // 检查日期
    if (MyRTC_Time[2] < 1 || MyRTC_Time[2] > 31)
        isValid = false;

     
}


void Usart1_PrintSensorData(void)
{

     
        // 格式化打印核心数据到串口1

//        USART1_Printf("心率：%d bpm\r\n", sensorData.hrAvg);
//        USART1_Printf("血氧：%d %% \r\n", sensorData.spo2Avg);
//       USART1_Printf("体温：%.1f ℃\r\n", (float)sensorData.temp/10);
 //       USART1_Printf("步数：%d 步\r\n", sensorData.stepCount);
//        USART1_Printf("跌倒状态：%s\r\n", FallDetect() ? "跌倒" : "未跌倒");
//        USART1_Printf("\r\n");

}

int main(void)
{
    SystemInit();	// 配置系统时钟为72M
    delay_init(72); // 延时函数初始化( 基于72MHz系统时钟 )
    LED_Init();		// LED初始化( GPIO配置 )
    Key_Init();		// 按键初始化
    BEEP_Init();	// 蜂鸣器初始化
    OLED_Init();	// OLED显示屏初始化
    DS18B20_Init(); // DS18B20 温度传感器初始化
	  
    while (1)
    {
        SensorScan(); // 获取传感器数据
        MyRTC_ReadTime();
		
			
			 Usart1_PrintSensorData();
			
        switch (mode)
        {
            case AUTO_MODE:		// 自动模式
                if(SetAuto() ==1)
				{
					OLED_autoPage1();	//显示主页面1固定信息
					SensorDataDisplay1();	//显示传感器1数据
				}
			 
                
                if (KeyNum == KEY_1)
                {
                    KeyNum = 0;
                    mode = MANUAL_MODE;		// 切换为手动模式
                    count_m = 1;
                    OLED_Clear();
                }
                
                if (KeyNum == KEY_Long1)
                {
                    KeyNum = 0;
                    mode = SETTINGS_MODE;	// 切换为设置模式
                    count_s = 1;
                    OLED_Clear();
                }
                
                Control_Manager();			// 调用控制函数
                break;
                
          
        }
        
        FLASH_WriteArray(FLASH_START_ADDR, MyRTC_Time, 6);  // 将RTC时间数组写入 Flash的指定地址

    }
}
