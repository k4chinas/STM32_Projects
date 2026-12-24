/*
 * sd_kart.c
 *
 *  Butun verileri saniyede bir SD karta CSV olarak yazar
 */

#include "sd_kart.h"
#include "fatfs.h"
#include "moduller.h"
#include "gps.h"
#include "sensor.h"
#include <stdio.h>
#include <string.h>

static const char baslik[] =
		"ms;saat;lon;lat;gps_hiz;hiz;ntc1;ntc2;ntc3;"
		"bms_v;bms_a;bms_w;bms_wh;soc;hucre_min;hucre_max;"
		"jm_v;jm_a;jm_wh;fc_v;fc_a;fc_wh;fc_ic;fc_dis;"
		"a0;a1;a2;a3;a8;a9;a10;a11\n";

volatile uint32_t sd_satir_sayisi = 0;
volatile uint32_t sd_hata = 0;
static uint8_t sd_hazir = 0;

/* Satiri hazirlar, veriMutex alinmis olmali. Susan modulun alanlari 0 yaziliyor */
int Sd_Satir(char *satir, int boyut){
	JM_DataTypeDef jm = {0};
	BMS_DataTypeDef bms = {0};
	FC_DataTypeDef fc = {0};
	GPS_DataTypeDef g = {0};
	float *a = Sensor.Analog;
	float vmin, vmax;
	int len;

	if(Modul[M_JM].online == 1) jm = JM;
	if(Modul[M_BMS].online == 1) bms = BMS;
	if(Modul[M_FC].online == 1) fc = FC;
	if(GPS.online == 1) g = GPS;

	vmin = vmax = bms.F_Voltage[0];
	for(int i = 1; i < 13; i++){
		if(bms.F_Voltage[i] < vmin) vmin = bms.F_Voltage[i];
		if(bms.F_Voltage[i] > vmax) vmax = bms.F_Voltage[i];
	}

	len = snprintf(satir, boyut,
			"%lu;%02d:%02d:%02d;%.6f;%.6f;%.1f;%d;%d;%d;%d;"
			"%.2f;%.2f;%.1f;%.1f;%d;%.2f;%.2f;"
			"%.2f;%.2f;%.1f;%.2f;%.2f;%.1f;%d;%d;"
			"%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f\n",
			(unsigned long)HAL_GetTick(), g.saat, g.dakika, g.saniye, g.lon, g.lat, g.hiz,
			Sensor.hiz, Sensor.NTC[0], Sensor.NTC[1], Sensor.NTC[2],
			bms.F_TotalVoltage, bms.F_Current, bms.F_Watt, bms.F_WattHour, bms.INT_SOC, vmin, vmax,
			jm.F_Voltage, jm.F_Current, jm.F_WattHour,
			fc.F_Voltage, fc.F_Current, fc.F_WattHour, fc.INT_iTemp, fc.INT_exTemp,
			a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
	if(len >= boyut) len = boyut - 1;
	return len;
}

static uint8_t Sd_Bagla(void){
	static uint32_t son_deneme = 0;

	/* Kart yoksa her saniye denemek bosuna */
	if(son_deneme != 0 && HAL_GetTick() - son_deneme < SD_RETRY_MS) return 0;
	son_deneme = HAL_GetTick();

	/* Kart cikarilip takildiysa surucunun bastan baslamasi lazim */
	FATFS_UnLinkDriver(USERPath);
	MX_FATFS_Init();
	return f_mount(&USERFatFS, USERPath, 1) == FR_OK;
}

/* Dosya her satirda kapatiliyor, guc aniden kesilirse en fazla son satir kaybolur */
void Sd_Yaz(const char *satir, int len){
	UINT bw = 0;
	FRESULT res;

	if(sd_hazir == 0){
		sd_hazir = Sd_Bagla();
		if(sd_hazir == 0) return;
	}

	res = f_open(&USERFile, LOG_DOSYASI, FA_OPEN_ALWAYS | FA_WRITE);
	if(res == FR_OK){
		if(f_size(&USERFile) == 0) res = f_write(&USERFile, baslik, strlen(baslik), &bw);
		if(res == FR_OK) res = f_lseek(&USERFile, f_size(&USERFile));
		if(res == FR_OK) res = f_write(&USERFile, satir, len, &bw);
		if(f_close(&USERFile) != FR_OK) res = FR_DISK_ERR;
	}

	if(res != FR_OK || (int)bw != len){
		sd_hazir = 0;
		sd_hata++;
		return;
	}
	sd_satir_sayisi++;
}
