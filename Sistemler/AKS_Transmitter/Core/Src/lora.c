/*
 * lora.c
 *
 *  Modul verilerini tek pakette toplayip LoRa ile gonderir
 */

#include "lora.h"
#include "moduller.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Ilk 3 byte adres ve kanal, alici tarafa gitmiyor */
uint8_t Lora_Buf[3 + LORA_PAKET];

/* Yaziyi paketteki yerine koyar, sigmayan kismi atar. Bos kalan byte'lar 0 olur */
static void Yaz(int yer, const char *s, int n){
	int len = strlen(s);
	if(len > n) len = n;
	memcpy(&Lora_Buf[3 + yer], s, len);
}

static void Sayi_Yaz(int yer, float sayi, int basamak, int n){
	char s[24];
	snprintf(s, sizeof(s), "%.*f", basamak, sayi);
	Yaz(yer, s, n);
}

/* Yakit pili degerleri carpanla tek byte'a sigdiriliyor */
static uint8_t Bayt(float deger){
	if(deger < 0) return 0;
	if(deger > 255) return 255;
	return (uint8_t)(deger + 0.5f);
}

/*
 * Alanlarin yeri AKS_Receiver'daki Lora_Data() ile ayni.
 * Cevap vermeyen modulun alanlari bos kaliyor, alici 0 okuyor.
 */
void Lora_Hazirla(uint8_t hiz){
	static const uint8_t ayrac[] = {6, 8, 10, 12, 21, 26, 34, 43, 49, 55, 62, 72, 82, 86};
	uint8_t *paket = &Lora_Buf[3];
	int sicaklik;
	float harcanan, kalan;

	memset(Lora_Buf, 0, sizeof(Lora_Buf));
	Lora_Buf[0] = LORA_ADDH;
	Lora_Buf[1] = LORA_ADDL;
	Lora_Buf[2] = LORA_CHAN;

	paket[0] = '$';
	for(unsigned i = 0; i < sizeof(ayrac); i++) paket[ayrac[i]] = '*';
	paket[LORA_PAKET - 1] = '#';

	paket[11] = hiz;

	if(Modul[M_BMS].online == 1){
		sicaklik = BMS.INT_Temprature[0];
		for(int i = 1; i < 3; i++){
			if(BMS.INT_Temprature[i] > sicaklik) sicaklik = BMS.INT_Temprature[i];
		}

		//Paketteki KE tek byte (en fazla 255), kalan enerjiyi Wh olarak burada hesapliyoruz
		harcanan = fabsf(BMS.F_WattHour);
		kalan = BATARYA_WH - harcanan;
		if(kalan < 0) kalan = 0;

		Yaz(1, BMS.S_TotalVoltage, 5);
		paket[7] = Bayt(BMS.INT_SOC);
		paket[9] = Bayt(sicaklik);
		Yaz(13, BMS.S_Current, 8); //Desarj eksi, isareti alici ceviriyor
		Sayi_Yaz(22, kalan, 0, 4);
		Sayi_Yaz(27, harcanan, 1, 7);
		Sayi_Yaz(83, Bayt(sicaklik), 0, 3);
	}

	if(Modul[M_FC].online == 1){
		paket[36] = Bayt(FC.INT_iTemp * 2);
		paket[37] = Bayt(FC.F_Voltage * 3);
		paket[39] = Bayt(FC.INT_exTemp * 2);
		paket[41] = Bayt(FC.F_Current * 5);
	}

	if(Modul[M_JM].online == 1){
		Sayi_Yaz(44, JM.F_Voltage, 2, 5);
		Sayi_Yaz(50, JM.F_Current, 2, 5);
		Sayi_Yaz(56, JM.F_WattHour, 1, 6);
	}

	if(Modul[M_GPS].online == 1){
		Sayi_Yaz(63, GPS.D_lon, 6, 9);
		Sayi_Yaz(73, GPS.D_lat, 6, 9);
	}
}

/*
 * 91 byte 9600 baud'da 95 ms suruyor, moduller beklemesin diye kesmeyle gonderiliyor
 */
void Lora_Transmit(uint8_t hiz){
	if(huart5.gState != HAL_UART_STATE_READY){
		return; //Onceki paket daha bitmemis
	}
	Lora_Hazirla(hiz);
	HAL_UART_Transmit_IT(&huart5, Lora_Buf, sizeof(Lora_Buf));
}
