/*
 * moduller.h
 *
 *  JM, BMS, yakit pili (FC) ve GPS modullerinin paketleri
 */

#ifndef INC_MODULLER_H_
#define INC_MODULLER_H_

#include "main.h"

/*
 * 1 -> UART4'te dogrudan NEO-6M var, NMEA okunuyor (22AKS karti)
 * 0 -> GPS de diger moduller gibi start/stop ile paket gonderiyor
 */
#define GPS_NMEA 1

#define TIMEOUT 100 // Modulden cevap bekleme suresi (ms)
#define VERI_OMRU 3000 // Bu sure (ms) paket gelmeyen modulun verisi kullanilmaz

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern UART_HandleTypeDef huart4;

/*
 * Her modul ayni sekilde calisiyor: AKS "start" baytini yollar, modul ilk ve son
 * bayti belli olan sabit uzunlukta bir paket gonderir, AKS "stop" ile susturur.
 */
typedef struct{
	UART_HandleTypeDef *huart;
	uint8_t Start; // Modulu konusturan bayt
	uint8_t Stop; // Modulu susturan bayt
	uint8_t First; // Paketin ilk bayti
	uint8_t Last; // Paketin son bayti
	uint8_t Length;
	uint8_t *Rx; // Paket buffer'i

	uint8_t data; // Kesmede gelen tek bayt
	volatile uint8_t index;
	volatile uint8_t ready; // 1 -> paket tamam
	uint8_t online; // 1 -> son VERI_OMRU icinde paket geldi
	uint32_t son_paket; // Son dogru paketin zamani (ms)
} Modul_TypeDef;

typedef struct{
	char S_Voltage[7];
	char S_Current[7];
	char S_WattHour[8];

	float F_Voltage;
	float F_Current;
	float F_Watt;
	float F_WattHour;
} JM_DataTypeDef;
/******************************************************************/
typedef struct{
	char S_Voltage[13][5]; // Hucre gerilimleri
	char S_Current[9];
	char S_TotalVoltage[6];
	char S_Watt[8];
	char S_WattHour[9];
	char S_Temprature[3][4];

	float F_Voltage[13];
	float F_TotalVoltage;
	float F_Current;
	float F_Watt;
	float F_WattHour;
	int INT_Temprature[3];
	int INT_SOC; // Bu ikisi pakette yazi degil, tek bayt
	int INT_KE;
} BMS_DataTypeDef;
/******************************************************************/
typedef struct{
	char S_Voltage[6];
	char S_Current[6];
	char S_WattHour[8];
	char S_iTemp[4];
	char S_exTemp[4];

	float F_Voltage;
	float F_Current;
	float F_Watt;
	float F_WattHour;
	int INT_iTemp;
	int INT_exTemp;
} FC_DataTypeDef;
/******************************************************************/
typedef struct{
	char S_date[4];
	char S_month[4];
	char S_year[5];

	char S_hour[4];
	char S_min[4];
	char S_sec[4];

	char S_lon[10];
	char S_lat[10];

	double D_lon;
	double D_lat;
} GPS_DataTypeDef;
/******************************************************************/

enum { M_JM, M_BMS, M_FC, M_GPS, M_SAYISI };

extern Modul_TypeDef Modul[M_SAYISI];
extern JM_DataTypeDef JM;
extern BMS_DataTypeDef BMS;
extern FC_DataTypeDef FC;
extern GPS_DataTypeDef GPS;

void Modul_Basla(void);
void Modul_Start(Modul_TypeDef *m);
void Modul_Stop(Modul_TypeDef *m);
void Modul_Handler(void);
void Modul_Bayt(Modul_TypeDef *m);
void Modul_RxCallback(UART_HandleTypeDef *huart);
void Modul_ErrorCallback(UART_HandleTypeDef *huart);
void GPS_Handler(void);

void Al(char *hedef, const uint8_t *kaynak, int uzunluk);
void JM_Data(void);
void BMS_Data(void);
void FC_Data(void);
void GPS_Data(void);

#endif /* INC_MODULLER_H_ */
