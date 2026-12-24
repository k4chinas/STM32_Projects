/*
 * data.c
 *
 *  Created on: Apr 14, 2023
 */

#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char S_voltages[HUCRE_SAYISI][5];
char S_total_voltage[6];
char S_watt_hour[9];
char S_watt[8];
char S_max_temperature[3];
char S_soc[7];
char S_speed[4];
char S_current[8];
char S_KE[6];

char S_FCV[6];
char S_FCS[4];
char S_FCA[6];
char S_FC12V[6];
char S_FCIS[4];
char S_FCW[8];

char S_JoulemeterVBUS[6];
char S_JoulemeterCurrent[6];
char S_JoulemeterWH[7];

char lon_buff[10];
char lat_buff[10];

uint8_t F_SOC;
uint8_t F_MaxTemp;
uint8_t F_Speed;
int kalan_e;

static char BMS[BMS_SIZE];
static char Joule[JOULE_SIZE];

/* DMA circular oldugu icin paket buffer'in ortasindan baslayabiliyor.
 * ilk: paketin ilk byte'inin buffer'daki yeri */
static void Hizala(const uint8_t *src, char *dst, int size, int ilk){
	for(int i = 0; i < size; i++) dst[i] = src[(ilk + i) % size];
}

/* Paketten n karakter alip sonuna '\0' koyar, ayrac gelirse orada biter */
static void Al(char *dst, const char *src, int n){
	int i;
	for(i = 0; i < n; i++){
		if(src[i] == '*' || src[i] == '!' || src[i] == '#' || src[i] == ';') break;
		dst[i] = src[i];
	}
	dst[i] = '\0';
}

static void BMS_Coz(void){
	int ilk = -1;
	for(int i = 0; i < BMS_SIZE; i++){
		if(Rx_data[i] == '$' && ilk < 0) ilk = i;
	}

	if(ilk >= 0) Hizala(Rx_data, BMS, BMS_SIZE, ilk);
	else memset(BMS, 0, sizeof(BMS));		// BMS'ten veri yok

	for(int i = 0; i < HUCRE_SAYISI; i++) Al(S_voltages[i], &BMS[1 + i * 5], 4);

	Al(S_total_voltage,   &BMS[66], 5);
	Al(S_watt_hour,       &BMS[72], 8);
	Al(S_watt,            &BMS[81], 7);
	Al(S_max_temperature, &BMS[89], 2);
	Al(S_soc,             &BMS[92], 6);
	Al(S_current,         &BMS[99], 5);

	F_SOC = (uint8_t)atoi(S_soc);
	F_MaxTemp = (uint8_t)atoi(S_max_temperature);

	/* Harcanan enerji BMS'ten eksi olarak geliyor */
	kalan_e = BATARYA_WH + atoi(S_watt_hour);
	if(kalan_e < 0) kalan_e = 0;
	if(kalan_e > 9999) kalan_e = 9999;		// LoRa paketinde 4 karakter yer var
	snprintf(S_KE, sizeof(S_KE), "%d", kalan_e);
}

static void Joulemeter_Coz(void){
	int son = -1;
	for(int i = 0; i < JOULE_SIZE; i++){
		if(JouleData[i] == ';') son = i;
	}

	if(son >= 0) Hizala(JouleData, Joule, JOULE_SIZE, son + 1);
	else memset(Joule, 0, sizeof(Joule));

	Al(S_JoulemeterVBUS,    &Joule[0], 5);
	Al(S_JoulemeterCurrent, &Joule[6], 5);
	Al(S_JoulemeterWH,      &Joule[12], 6);
}

static void FC_Coz(void){
	float volt = FC_Data[2] / 3.0f;
	float amper = FC_Data[6] / 5.0f;

	snprintf(S_FCV,   sizeof(S_FCV),   "%.1f", volt);
	snprintf(S_FCA,   sizeof(S_FCA),   "%.1f", amper);
	snprintf(S_FCW,   sizeof(S_FCW),   "%.1f", volt * amper);
	snprintf(S_FC12V, sizeof(S_FC12V), "%.1f", FC_Data[7] / 10.0f);
	snprintf(S_FCS,   sizeof(S_FCS),   "%d", FC_Data[4] / 2);
	snprintf(S_FCIS,  sizeof(S_FCIS),  "%d", FC_Data[1] / 2);
}

void DATA(void){
	BMS_Coz();
	Joulemeter_Coz();
	FC_Coz();

	F_Speed = (uint8_t)speed;
	snprintf(S_speed, sizeof(S_speed), "%d", F_Speed);

	snprintf(lon_buff, sizeof(lon_buff), "%.6f", gps.longitude);
	snprintf(lat_buff, sizeof(lat_buff), "%.6f", gps.latitude);
}
