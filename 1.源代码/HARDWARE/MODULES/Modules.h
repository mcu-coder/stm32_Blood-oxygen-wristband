#ifndef	__MODULES_H_
#define __MODULES_H_

#include "stm32f10x.h"                  // Device header


typedef struct
{
	int32_t hrAvg;//心率
	int32_t spo2Avg;//血氧浓度
	short temp;//温度
	u16 stepCount;

}SensorModules;

typedef struct
{

    uint16_t hrMin ;    // 心率下限
    uint16_t hrMax;   // 心率上限
    uint16_t spo2Min;  // 血氧下限
    uint16_t spo2Max; // 血氧上限
    uint16_t tempMin;  // 体温下限
    uint16_t tempMax; // 体温上限
	
}SensorThresholdValue;

typedef struct
{
  uint8_t BEEP_Flag;
  uint8_t LED_Flag;



}DriveModules;


extern SensorModules sensorData;			//声明传感器模块的结构体变量
extern SensorThresholdValue Sensorthreshold;	//声明传感器阈值结构体变量
extern DriveModules driveData;				//声明驱动器状态的结构体变量
void SensorScan(void);
uint8_t FallDetect(void );

#endif
