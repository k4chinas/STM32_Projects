/*
 * moduller.c
 *
 *  JM, BMS, yakit pili (FC) ve GPS modullerinin okunmasi
 */

#include "moduller.h"
#include "lwgps/lwgps.h"
#include <stdlib.h>
#include <string.h>

#if GPS_NMEA
#define SORGU_SAYISI M_GPS // GPS kendiliginden gonderiyor, sorgulanmiyor
#else
#define SORGU_SAYISI M_SAYISI
#endif

uint8_t JM_Rx[23];
uint8_t BMS_Rx[114];
uint8_t FC_Rx[29];
uint8_t GPS_Rx[46];

Modul_TypeDef Modul[M_SAYISI] = {
		[M_JM]  = { &huart1, 0xFA, 0xFD, 0xFB, 0xFC, sizeof(JM_Rx),  JM_Rx },
		[M_BMS] = { &huart2, 0xEA, 0xED, 0xEB, 0xEC, sizeof(BMS_Rx), BMS_Rx },
		[M_FC]  = { &huart3, 0xDA, 0xDD, 0xDB, 0xDC, sizeof(FC_Rx),  FC_Rx },
		[M_GPS] = { &huart4, 0xCA, 0xCD, 0xCB, 0xCC, sizeof(GPS_Rx), GPS_Rx },
};

uint8_t aktif = M_JM; // O an dinlenen modul
uint32_t sorgu_zamani = 0;

JM_DataTypeDef JM;
BMS_DataTypeDef BMS;
FC_DataTypeDef FC;
GPS_DataTypeDef GPS;

//NMEA baytlari kesmede buraya yaziliyor, ana dongude isleniyor
lwgps_t gps;
uint8_t gps_tampon[256]; //uint8_t indexler kendiliginden basa donuyor
volatile uint8_t gps_yaz = 0;
uint8_t gps_oku = 0;

void Modul_Basla(void){
#if GPS_NMEA
	lwgps_init(&gps);
	HAL_UART_Receive_IT(&huart4, &Modul[M_GPS].data, 1);
#endif
	Modul_Start(&Modul[aktif]);
}

void Modul_RxCallback(UART_HandleTypeDef *huart){
	Modul_TypeDef *m = &Modul[aktif];

#if GPS_NMEA
	if(huart == &huart4){
		gps_tampon[gps_yaz] = Modul[M_GPS].data;
		gps_yaz++;
		HAL_UART_Receive_IT(&huart4, &Modul[M_GPS].data, 1);
		return;
	}
#endif
	if(huart != m->huart){
		return; //Sirasi gecmis modulden gec gelen bayt
	}
	Modul_Bayt(m);
	if(m->ready == 0){
		HAL_UART_Receive_IT(m->huart, &m->data, 1);
	}
}

/*
 * Overrun gibi hatalarda HAL almayi durduruyor, yeniden baslatmazsak modul sonuna kadar susar
 */
void Modul_ErrorCallback(UART_HandleTypeDef *huart){
	Modul_TypeDef *m = &Modul[aktif];

#if GPS_NMEA
	if(huart == &huart4){
		HAL_UART_Receive_IT(&huart4, &Modul[M_GPS].data, 1);
		return;
	}
#endif
	if((huart == m->huart) && (m->ready == 0)){
		m->index = 0;
		HAL_UART_Receive_IT(m->huart, &m->data, 1);
	}
}

/*
 * Gelen bayti pakete ekler. Ilk bayt gorulunce bastan baslar,
 * uzunluk dolunca son bayt da dogruysa paket hazir demektir.
 */
void Modul_Bayt(Modul_TypeDef *m){
	if(m->data == m->First){
		m->index = 0;
	}
	else if(m->index == 0){
		return; //Paketin ortasindan yakaladik, basini bekle
	}

	m->Rx[m->index] = m->data;
	m->index++;
	if(m->index == m->Length){
		if(m->data == m->Last){
			m->ready = 1;
		}
		m->index = 0;
	}
}

void Modul_Start(Modul_TypeDef *m){
	m->index = 0;
	m->ready = 0;
	__HAL_UART_CLEAR_OREFLAG(m->huart); //Onceden kalan bayt varsa at
	HAL_UART_Receive_IT(m->huart, &m->data, 1);
	HAL_UART_Transmit(m->huart, &m->Start, 1, 10);
	sorgu_zamani = HAL_GetTick();
}

void Modul_Stop(Modul_TypeDef *m){
	HAL_UART_AbortReceive(m->huart);
	HAL_UART_Transmit(m->huart, &m->Stop, 1, 10);
}

/*
 * Moduller sirayla sorgulaniyor. Paket gelince ya da TIMEOUT dolunca sonrakine geciliyor,
 * boylece bir modul susarsa digerleri etkilenmiyor.
 */
void Modul_Handler(void){
	Modul_TypeDef *m = &Modul[aktif];

	if(m->ready == 1){
		m->online = 1;
		m->son_paket = HAL_GetTick();
		if(aktif == M_JM) JM_Data();
		else if(aktif == M_BMS) BMS_Data();
		else if(aktif == M_FC) FC_Data();
		else if(aktif == M_GPS) GPS_Data();
	}
	else if((HAL_GetTick() - sorgu_zamani) >= TIMEOUT){
		if((HAL_GetTick() - m->son_paket) > VERI_OMRU){
			m->online = 0;
		}
	}
	else{
		return; //Bekle
	}

	Modul_Stop(m);
	aktif = (aktif + 1) % SORGU_SAYISI;
	Modul_Start(&Modul[aktif]);
}

/*
 * NEO-6M'in satirlarini isler. Konum gecerliyse GPS yapisini doldurur.
 */
void GPS_Handler(void){
#if GPS_NMEA
	Modul_TypeDef *m = &Modul[M_GPS];
	uint8_t yeni = 0;

	while(gps_oku != gps_yaz){
		lwgps_process(&gps, &gps_tampon[gps_oku], 1);
		gps_oku++;
		yeni = 1;
	}

	if((yeni == 1) && (gps.fix > 0) && gps.is_valid){
		GPS.D_lon = gps.longitude;
		GPS.D_lat = gps.latitude;
		m->online = 1;
		m->son_paket = HAL_GetTick();
	}
	else if((HAL_GetTick() - m->son_paket) > VERI_OMRU){
		m->online = 0;
	}
#endif
}

/*
 * Paketten yazi alir, sonuna '\0' koyar. Hedef dizi uzunluk + 1 olmali.
 */
void Al(char *hedef, const uint8_t *kaynak, int uzunluk){
	memcpy(hedef, kaynak, uzunluk);
	hedef[uzunluk] = '\0';
}

void JM_Data(void){
	Al(JM.S_Voltage, &JM_Rx[1], 6);
	Al(JM.S_Current, &JM_Rx[8], 6);
	Al(JM.S_WattHour, &JM_Rx[15], 7);

	JM.F_Voltage = atof(JM.S_Voltage);
	JM.F_Current = atof(JM.S_Current);
	JM.F_WattHour = atof(JM.S_WattHour);
	JM.F_Watt = JM.F_Voltage * JM.F_Current; //Pakette yok
}
void BMS_Data(void){
	//Hucreler 1. bayttan basliyor, 4 karakter + ayrac
	for(int i = 0; i < 13; i++){
		Al(BMS.S_Voltage[i], &BMS_Rx[1 + (i * 5)], 4);
		BMS.F_Voltage[i] = atof(BMS.S_Voltage[i]);
	}
	Al(BMS.S_Current, &BMS_Rx[66], 8);
	Al(BMS.S_TotalVoltage, &BMS_Rx[75], 5);
	Al(BMS.S_Watt, &BMS_Rx[81], 7);
	Al(BMS.S_WattHour, &BMS_Rx[89], 8);
	BMS.INT_SOC = BMS_Rx[98];
	BMS.INT_KE = BMS_Rx[100];
	for(int i = 0; i < 3; i++){
		Al(BMS.S_Temprature[i], &BMS_Rx[102 + (i * 4)], 3);
		BMS.INT_Temprature[i] = atoi(BMS.S_Temprature[i]);
	}

	BMS.F_Current = atof(BMS.S_Current);
	BMS.F_TotalVoltage = atof(BMS.S_TotalVoltage);
	BMS.F_Watt = atof(BMS.S_Watt);
	BMS.F_WattHour = atof(BMS.S_WattHour);
}
void FC_Data(void){
	Al(FC.S_Current, &FC_Rx[1], 5);
	Al(FC.S_Voltage, &FC_Rx[7], 5);
	Al(FC.S_WattHour, &FC_Rx[13], 7);
	Al(FC.S_iTemp, &FC_Rx[21], 3);
	Al(FC.S_exTemp, &FC_Rx[25], 3);

	FC.F_Current = atof(FC.S_Current);
	FC.F_Voltage = atof(FC.S_Voltage);
	FC.F_WattHour = atof(FC.S_WattHour);
	FC.F_Watt = FC.F_Voltage * FC.F_Current; //Pakette yok
	FC.INT_iTemp = atoi(FC.S_iTemp);
	FC.INT_exTemp = atoi(FC.S_exTemp);
}
void GPS_Data(void){
	Al(GPS.S_date, &GPS_Rx[1], 3);
	Al(GPS.S_month, &GPS_Rx[5], 3);
	Al(GPS.S_year, &GPS_Rx[9], 4);

	Al(GPS.S_hour, &GPS_Rx[14], 3);
	Al(GPS.S_min, &GPS_Rx[18], 3);
	Al(GPS.S_sec, &GPS_Rx[22], 3);

	Al(GPS.S_lon, &GPS_Rx[26], 9);
	Al(GPS.S_lat, &GPS_Rx[36], 9);
	GPS.D_lon = atof(GPS.S_lon);
	GPS.D_lat = atof(GPS.S_lat);
}
