#include "GPS.h"

char lat_str[10] = {0}, lon_str[10] = {0};  
unsigned char N_S[2] = {0}, E_W[2] = {0};  

// 
	GPS_DataTypeDef GPS_Data;

// 
	static unsigned char latitude[11] = {0};  // 纬度转换临时数组
	static unsigned char longitude[12] = {0}; // 经度转换临时数组
	
//	static unsigned char N_S[2] = {0};        // 半球临时存储
//	static unsigned char E_W[2] = {0};        // 半球临时存储


/******************************************************************
 * 函数名：GPS_Init
 * 功能：GPS模块初始化（清理缓冲区、重置状态标志）
 ******************************************************************/
void GPS_Init(void) 
{
    memset(&GPS_Data, 0, sizeof(GPS_DataTypeDef)); // 清空结构体
    GPS_Data.isGetData = false;
    GPS_Data.isParseData = false;
    GPS_Data.isUsefull = false;
}

/******************************************************************
 * 函数名：GPS_ErrorLog
 * 功能：GPS解析错误提示
 ******************************************************************/
void GPS_ErrorLog(int num)
{
    printf("GPS ERROR%d: Parse Failed!\r\n", num);
   
    GPS_Data.isParseData = false;
    GPS_Data.isUsefull = false;
}

/******************************************************************
 * 函数名：GPS_ParseBuffer
 * 功能：解析NMEA协议数据（增加帧头校验、长度限制、空指针容错）
 ******************************************************************/
void GPS_ParseBuffer(void)
{
    char *subString = NULL;
    char *subStringNext = NULL;
    char i = 0;
    char usefullBuffer[2] = {0};
    // 1. 先校验NMEA帧头（以GPRMC为例，根据实际帧调整）
    if (strstr(GPS_Data.GPS_Buffer, "$GPRMC") == NULL) {
        GPS_ErrorLog(0); // 非目标帧，直接返回
        return;
    }

    if (GPS_Data.isGetData)
    {
        GPS_Data.isGetData = false;
        printf("************** GPS Raw Data **************\r\n");
        printf("%s\r\n", GPS_Data.GPS_Buffer);

        subString = GPS_Data.GPS_Buffer; // 从帧头开始解析
        for (i = 0; i <= 6; i++)
        {
            // 找下一个逗号，失败则退出解析
            if ((subStringNext = strstr(subString, ",")) == NULL) {
                GPS_ErrorLog(2);
                return;
            }
            // 计算字段长度，限制最大长度防止越界
            int len = subStringNext - subString;
            if (len <= 0 || len > 32) { // 限制最大字段长度32
                subString = subStringNext + 1;
                continue;
            }

            switch (i)
            {
                case 1: // UTC时间
                    len = len > sizeof(GPS_Data.UTCTime)-1 ? sizeof(GPS_Data.UTCTime)-1 : len;
                    memset(GPS_Data.UTCTime, 0, sizeof(GPS_Data.UTCTime));
                    memcpy(GPS_Data.UTCTime, subString, len);
                    break;
                case 2: // 定位有效性
                    len = len > sizeof(usefullBuffer)-1 ? sizeof(usefullBuffer)-1 : len;
                    memset(usefullBuffer, 0, sizeof(usefullBuffer));
                    memcpy(usefullBuffer, subString, len);
                    break;
                case 3: // 纬度
                    len = len > sizeof(GPS_Data.latitude)-1 ? sizeof(GPS_Data.latitude)-1 : len;
                    memset(GPS_Data.latitude, 0, sizeof(GPS_Data.latitude));
                    memcpy(GPS_Data.latitude, subString, len);
                    break;
                case 4: // 南北半球
                    len = len > sizeof(GPS_Data.N_S)-1 ? sizeof(GPS_Data.N_S)-1 : len;
                    memset(GPS_Data.N_S, 0, sizeof(GPS_Data.N_S));
                    memcpy(GPS_Data.N_S, subString, len);
                    break;
                case 5: // 经度
                    len = len > sizeof(GPS_Data.longitude)-1 ? sizeof(GPS_Data.longitude)-1 : len;
                    memset(GPS_Data.longitude, 0, sizeof(GPS_Data.longitude));
                    memcpy(GPS_Data.longitude, subString, len);
                    break;
                case 6: // 东西半球
                    len = len > sizeof(GPS_Data.E_W)-1 ? sizeof(GPS_Data.E_W)-1 : len;
                    memset(GPS_Data.E_W, 0, sizeof(GPS_Data.E_W));
                    memcpy(GPS_Data.E_W, subString, len);
                    break;
                default:
                    break;
            }
            subString = subStringNext + 1; // 指向下一字段起始
        }

        // 设置解析状态和有效性
        GPS_Data.isParseData = true;
        GPS_Data.isUsefull = (usefullBuffer[0] == 'A') ? true : false;
    }
}
/******************************************************************
 * 函数名：GPS_PrintAndDisplay
 * 功能：经纬度转换+显示（增加空指针/长度校验）
 ******************************************************************/
void GPS_PrintAndDisplay(void)
{
    float lat_decimal = 0.0f;
    float lon_decimal = 0.0f;
    u16 lat_deg = 0, lat_min_part = 0;
    u16 lon_deg = 0, lon_min_part = 0;

    if (!GPS_Data.isParseData) return; 
    GPS_Data.isParseData = false;

    // ========== 1. 固定显示“经度：”“纬度：”标签（确保标签不被覆盖） ==========
    // 先重绘标签（防止被误覆盖）
    OLED_ShowChinese(0, 16, 38, 16, 1);	// 经
    OLED_ShowChinese(16, 16, 48, 16, 1);	// 度
    OLED_ShowChar(32, 16, ':', 16, 1);		
    OLED_ShowChinese(0, 32, 39, 16, 1);	// 纬
    OLED_ShowChinese(16, 32, 48, 16, 1);	// 度
    OLED_ShowChar(32, 32, ':', 16, 1);

    if (GPS_Data.isUsefull)
    {
        GPS_Data.isUsefull = false;
        N_S[0] = GPS_Data.N_S[0];
        E_W[0] = GPS_Data.E_W[0];

        // 纬度转换（保留原有逻辑）
        if (strlen(GPS_Data.latitude) < 4) { 
            printf("Latitude data invalid!\r\n");
           
            OLED_ShowString(45, 32, (u8*)"Invalid   ", 16, 1);
            return;
        }
        printf("Latitude (NMEA) = %s → ", GPS_Data.latitude);
        memset(latitude, 0, sizeof(latitude));
        int lat_len = strlen(GPS_Data.latitude) > 10 ? 10 : strlen(GPS_Data.latitude);
        memcpy(latitude, GPS_Data.latitude, lat_len);
        
        char *dot = strchr((char*)latitude, '.');
        if (dot == NULL) {
            lat_deg = (latitude[0]-'0')*10 + (latitude[1]-'0');
            lat_min_part = (latitude[2]-'0')*10 + (latitude[3]-'0');
            lat_decimal = lat_deg + lat_min_part / 60.0f;
        } else {
            lat_deg = (latitude[0]-'0')*10 + (latitude[1]-'0');
            u8 min_int = (latitude[2]-'0')*10 + (latitude[3]-'0');
            float min_dec = atof(dot);
            lat_decimal = lat_deg + (min_int + min_dec) / 60.0f;
        }

        // 经度转换（保留原有逻辑）
        if (strlen(GPS_Data.longitude) < 5) { 
            printf("Longitude data invalid!\r\n");
           
            OLED_ShowString(45, 16, (u8*)"Invalid   ", 16, 1);
            return;
        }
        printf("Longitude (NMEA) = %s → ", GPS_Data.longitude);
        memset(longitude, 0, sizeof(longitude));
        int lon_len = strlen(GPS_Data.longitude) > 11 ? 11 : strlen(GPS_Data.longitude);
        memcpy(longitude, GPS_Data.longitude, lon_len);
        
        dot = strchr((char*)longitude, '.');
        if (dot == NULL) {
            lon_deg = (longitude[0]-'0')*100 + (longitude[1]-'0')*10 + (longitude[2]-'0');
            lon_min_part = (longitude[3]-'0')*10 + (longitude[4]-'0');
            lon_decimal = lon_deg + lon_min_part / 60.0f;
        } else {
            lon_deg = (longitude[0]-'0')*100 + (longitude[1]-'0')*10 + (longitude[2]-'0');
            u8 min_int = (longitude[3]-'0')*10 + (longitude[4]-'0');
            float min_dec = atof(dot);
            lon_decimal = lon_deg + (min_int + min_dec) / 60.0f;
        }

        // ========== 2. 格式化经纬度（限制缓冲区长度） ==========
        memset(lat_str, 0, sizeof(lat_str));
        memset(lon_str, 0, sizeof(lon_str));
        
        snprintf(lat_str, sizeof(lat_str), "%.5f", lat_decimal); // 用snprintf防溢出
        snprintf(lon_str, sizeof(lon_str), "%.5f", lon_decimal);



        // ========== 4. 精准显示数值+半球（固定位置，不越界） ==========
       
        int lon_show_len = strlen(lon_str) > 8 ? 8 : strlen(lon_str);
        OLED_ShowString(45, 16, (u8*)lon_str, 16, 1);
        // 半球符号显示在数值后（45 + 8*8 = 109px位置），避免覆盖
        OLED_ShowChar(45 + lon_show_len*8, 16, E_W[0], 16, 1);
        printf("Longitude = %s%s\r\n", lon_str, E_W);

        // 纬度显示：45,32 起始，最多显示8个字符
        int lat_show_len = strlen(lat_str) > 8 ? 8 : strlen(lat_str);
        OLED_ShowString(45, 32, (u8*)lat_str, 16, 1);
        OLED_ShowChar(45 + lat_show_len*8, 32, N_S[0], 16, 1);
        printf("Latitude = %s%s\r\n", lat_str, N_S);
        printf("----------------------------------------\r\n");
    } else {
        printf("GPS Data is not usefull! Please check signal.\r\n");
  

        OLED_ShowString(45, 16, (u8*)"Invalid   ", 16, 1);
        OLED_ShowString(45, 32, (u8*)"Invalid   ", 16, 1);
    }
    OLED_Refresh(); // 强制刷新，确保显示生效
}
/******************************************************************
 * 函数名：GPS_ClearBuffer
 * 功能：清理GPS缓冲区与状态标志
 ******************************************************************/
void GPS_ClearBuffer(void) 
{
    memset(GPS_Data.GPS_Buffer, 0, sizeof(GPS_Data.GPS_Buffer));
    memset(latitude, 0, sizeof(latitude));
    memset(longitude, 0, sizeof(longitude));
    // 注释以下两行，保留经纬度字符串
    // memset(lat_str, 0, sizeof(lat_str));
    // memset(lon_str, 0, sizeof(lon_str));
    memset(N_S, 0, sizeof(N_S));
    memset(E_W, 0, sizeof(E_W));
    GPS_Data.isGetData = false;
    GPS_Data.isParseData = false;
}
/******************************************************************
 * 函数名：GPS_GetLatStr 和 GPS_GetLonStr
 * 功能：获得经纬度字符串的接口函数
 ******************************************************************/
char* GPS_GetLatStr(void)
{
	return lat_str ; 
}

char* GPS_GetLonStr(void)
{
	return lon_str ; 
}


