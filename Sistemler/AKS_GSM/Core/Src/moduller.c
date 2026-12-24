/*
 * moduller.c
 *
 *  JM, BMS ve yakit pili (FC) modullerinin RS-485 uzerinden okunmasi
 */

#include "moduller.h"
#include <stdlib.h>
#include <string.h>

uint8_t JM_Rx[23];
uint8_t BMS_Rx[114];
uint8_t FC_Rx[29];

/* Hangi modul hangi RS-485 kanalina takiliysa buradan degistirilir */
Modul_TypeDef Modul[M_SAYISI] = {
		[M_JM]  = { &huart7, RS485_1_GPIO_Port, RS485_1_Pin, 0xFA, 0xFD, 0xFB, 0xFC, sizeof(JM_Rx),  JM_Rx },
		[M_BMS] = { &huart8, RS485_2_GPIO_Port, RS485_2_Pin, 0xEA, 0xED, 0xEB, 0xEC, sizeof(BMS_Rx), BMS_Rx },
		[M_FC]  = { &huart9, RS485_3_GPIO_Port, RS485_3_Pin, 0xDA, 0xDD, 0xDB, 0xDC, sizeof(FC_Rx),  FC_Rx },
};

JM_DataTypeDef JM;
BMS_DataTypeDef BMS;
FC_DataTypeDef FC;

void Modul_RxCallback(UART_HandleTypeDef *huart){
	for(int i = 0; i < M_SAYISI; i++){
		Modul_TypeDef *m = &Modul[i];

		if(huart != m->huart) continue;
		Modul_Bayt(m);
		if(m->ready == 0){
			HAL_UART_Receive_IT(m->huart, &m->data, 1);
		}
		else{
			osThreadFlagsSet(modulTaskHandle, PAKET_HAZIR);
		}
	}
}

/*
 * Overrun gibi hatalarda HAL almayi durduruyor, yeniden baslatmazsak bu sorgu bosa gider
 */
void Modul_ErrorCallback(UART_HandleTypeDef *huart){
	for(int i = 0; i < M_SAYISI; i++){
		Modul_TypeDef *m = &Modul[i];

		if((huart == m->huart) && (m->ready == 0)){
			m->index = 0;
			HAL_UART_Receive_IT(m->huart, &m->data, 1);
		}
	}
}

/*
 * Hat tek cift oldugu icin yon pini sadece gonderirken 1 oluyor.
 * HAL_UART_Transmit son bit de cikana kadar bekliyor, pin erken dusmuyor.
 */
static void Rs485_Gonder(Modul_TypeDef *m, uint8_t bayt){
	HAL_GPIO_WritePin(m->DE_Port, m->DE_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(m->huart, &bayt, 1, 10);
	HAL_GPIO_WritePin(m->DE_Port, m->DE_Pin, GPIO_PIN_RESET);
}

/*
 * Modulden bir paket ister. Paket gelene kadar task uyuyor, islemciyi digerleri kullaniyor.
 */
void Modul_Sorgula(Modul_TypeDef *m){
	uint32_t bayrak;

	m->index = 0;
	m->ready = 0;
	osThreadFlagsClear(PAKET_HAZIR);
	__HAL_UART_CLEAR_OREFLAG(m->huart); //Onceden kalan bayt varsa at
	HAL_UART_Receive_IT(m->huart, &m->data, 1);
	Rs485_Gonder(m, m->Start);

	bayrak = osThreadFlagsWait(PAKET_HAZIR, osFlagsWaitAny, TIMEOUT);

	HAL_UART_AbortReceive(m->huart);
	osDelay(1); //Modul hatti biraksin
	Rs485_Gonder(m, m->Stop);

	osMutexAcquire(veriMutexHandle, osWaitForever);
	if(bayrak == PAKET_HAZIR){
		m->online = 1;
		m->son_paket = HAL_GetTick();
		if(m == &Modul[M_JM]) JM_Data();
		else if(m == &Modul[M_BMS]) BMS_Data();
		else if(m == &Modul[M_FC]) FC_Data();
	}
	else if((HAL_GetTick() - m->son_paket) > VERI_OMRU){
		m->online = 0;
	}
	osMutexRelease(veriMutexHandle);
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
