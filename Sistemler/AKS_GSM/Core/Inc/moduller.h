/*
 * moduller.h
 *
 *  JM, BMS ve yakit pili (FC) modulleri, her biri ayri RS-485 kanalinda
 */

#ifndef INC_MODULLER_H_
#define INC_MODULLER_H_

#include "main.h"
#include "cmsis_os.h"

#define TIMEOUT 100 // Modulden cevap bekleme suresi (ms)
#define VERI_OMRU 3000 // Bu sure (ms) paket gelmeyen modulun verisi kullanilmaz
#define PAKET_HAZIR 0x01 // Kesmeden modulTask'a gonderilen bayrak

extern UART_HandleTypeDef huart7;
extern UART_HandleTypeDef huart8;
extern UART_HandleTypeDef huart9;
extern osThreadId_t modulTaskHandle;
extern osMutexId_t veriMutexHandle;

/*
 * Her modul ayni sekilde calisiyor: AKS "start" baytini yollar, modul ilk ve son
 * bayti belli olan sabit uzunlukta bir paket gonderir, AKS "stop" ile susturur.
 */
typedef struct{
	UART_HandleTypeDef *huart;
	GPIO_TypeDef *DE_Port; // MAX485 yon pini, 1 -> gonder, 0 -> dinle
	uint16_t DE_Pin;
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

enum { M_JM, M_BMS, M_FC, M_SAYISI };

/* Bu veriler birden fazla task'ta kullaniliyor, veriMutex alinmadan dokunma */
extern Modul_TypeDef Modul[M_SAYISI];
extern JM_DataTypeDef JM;
extern BMS_DataTypeDef BMS;
extern FC_DataTypeDef FC;

void Modul_Sorgula(Modul_TypeDef *m);
void Modul_Bayt(Modul_TypeDef *m);
void Modul_RxCallback(UART_HandleTypeDef *huart);
void Modul_ErrorCallback(UART_HandleTypeDef *huart);

void Al(char *hedef, const uint8_t *kaynak, int uzunluk);
void JM_Data(void);
void BMS_Data(void);
void FC_Data(void);

#endif /* INC_MODULLER_H_ */
