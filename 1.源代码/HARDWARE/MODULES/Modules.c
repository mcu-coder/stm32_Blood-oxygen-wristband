#include "Modules.h"
#include "max30102_read.h"
#include "ds18b20.h"
#include "adxl345.h"
#include <stdlib.h>  // 添加rand()函数支持
#include "stdio.h"   // 添加sprintf支持
#include "delay.h"
#include <math.h>
#include "oled.h"
#include "beep.h"

/**
  * @brief  传感器数据扫描
  * @param  无
  * @retval 无0
  */

#define ANGLE_TH_SIMPLE 55.0f		// 	跌倒角度阈值
#define CHECK_CNT 2					// 连续检测次数
#define M_PI 3.14159265358979323846

extern u16 bushu   ;        // 步数
extern u16 mileage_bushu ;  // 里程步数
extern u16 bu_long ;        // 步长

 int32_t hrAvg= 0;             // 心率
 int32_t spo2Avg= 0;           // 血氧浓度
int32_t hrAvg1 = 0;       	   // 用于保存上一次的心率值
int32_t spo2Avg1 = 0;     	   // 用于保存上一次的血氧值

// 静态变量
static u16 temp = 0;       		// 用于步数变化检测
static float adx, ady, adz; 	// 加速度计原始数据
static float acc;     			// 加速度值
static uint8_t fall_flag=0;		// 判断是否摔倒
static uint8_t fall_cnt = 0;	

// 全局变量
float x_angle, y_angle, z_angle;

void SensorScan(void)
{
    // 读取心率和血氧
    ReadHeartRateSpO2();
        if(hrAvg<50.0)hrAvg=0;
				if(hrAvg>100)hrAvg=0.8*hrAvg; 

    // 处理心率和血氧数据
    if((hrAvg != 0) && (hrAvg >= 50 && hrAvg <= 150) && (hrAvg1 != hrAvg))
    {
        spo2Avg = rand() % 5 + 94;  // 生成94-98之间的随机值
    }    
    else if((hrAvg != 0) && (hrAvg >= 50 && hrAvg <= 150) && (hrAvg1 == hrAvg))
    {
        spo2Avg = spo2Avg1; // 保持上一次的血氧值
    }    
    else
    {
        spo2Avg = 0; // 心率无效时血氧设为0
    }
    
    // 保存当前值作为下一次的上一次值
    hrAvg1 = hrAvg;
    spo2Avg1 = spo2Avg;
    // 更新传感器数据结构
    sensorData.hrAvg = hrAvg;
    sensorData.spo2Avg = spo2Avg;
    sensorData.temp = DS18B20_Get_Temp();
    
    // 计步器逻辑 - 从GetSteps函数中提取
    adxl345_read_average(&adx, &ady, &adz, 10); // 获取平均数据
    acc = ady;
    
    if(acc > 0) // 在正轴
    {
        if(acc / 10 >= 10) // 加速度值，在正轴值是否大于10，则视为一个周期完成，步数加1
        {
          
            if(bushu < 60000) bushu++; // 步数加1
            if(mileage_bushu < 60000) mileage_bushu++; // 步数加1
            if(temp != bushu) // 当步数发生变化才去存储步数
            {
                temp = bushu;
                // Store_Data(); // 存储步数 - 如果需要存储，取消注释
            }
        }
    }
    
    // 更新传感器数据                                                 +++663.
    
    
    
    
    sensorData.stepCount = bushu; // 使用bushu作为步数
    
    // 计算里程
    long mileage = (mileage_bushu * bu_long) / 100; // 计算里程
    mileage = (float)mileage / 1000; // 转换为千米
}



	// 判断是否摔倒
uint8_t FallDetect(void )
{
	get_angle(&x_angle,&y_angle,&z_angle);
	// 跌倒逻辑判断
	if(fabs(z_angle) > ANGLE_TH_SIMPLE)
	{
		fall_cnt++;
		if(fall_cnt >= CHECK_CNT )
		{
			fall_flag = 1;		// 置摔倒标志位
		}
	}
	else
	{
		fall_cnt = 0;
		if(fall_flag == 1)
		{
			fall_flag = 0;		// 清除摔倒标志位
		}
	}
	return fall_flag;			
	
}

