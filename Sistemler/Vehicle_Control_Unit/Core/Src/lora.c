/*
 * lora.c
 *
 *  Created on: Apr 14, 2023
 */

#include "lora.h"
#include "data.h"
#include <string.h>

/* Ilk 3 byte adres ve kanal, alici tarafa gitmiyor */
static uint8_t Lora_Buf[3 + LORA_PAKET];

/* Yaziyi paketteki yerine koyar, bos kalan byte'lar 0 olur */
static void Yaz(int yer, const char *s, int n){
	int len = strlen(s);
	if(len > n) len = n;
	memcpy(&Lora_Buf[3 + yer], s, len);
}

void Lora_Transmit(void){
	static const uint8_t ayrac[] = {6, 8, 10, 12, 21, 26, 34, 43, 49, 55, 62, 72, 82, 86};
	uint8_t *paket = &Lora_Buf[3];

	memset(Lora_Buf, 0, sizeof(Lora_Buf));
	Lora_Buf[0] = LORA_ADDH;
	Lora_Buf[1] = LORA_ADDL;
	Lora_Buf[2] = LORA_CHAN;

	paket[0] = '$';
	for(unsigned i = 0; i < sizeof(ayrac); i++) paket[ayrac[i]] = '*';
	paket[LORA_PAKET - 1] = '#';

	Yaz(1, S_total_voltage, 5);
	paket[7]  = F_SOC;
	paket[9]  = F_MaxTemp;
	paket[11] = F_Speed;
	Yaz(13, S_current, 8);
	Yaz(22, S_KE, 4);
	if(S_watt_hour[0] != '\0') Yaz(27, &S_watt_hour[1], 7);	// eksi isareti gonderilmiyor

	memcpy(&paket[35], FC_Data, FC_SIZE);

	Yaz(44, S_JoulemeterVBUS, 5);
	Yaz(50, S_JoulemeterCurrent, 5);
	Yaz(56, S_JoulemeterWH, 6);

	Yaz(63, lon_buff, 9);
	Yaz(73, lat_buff, 9);
	Yaz(83, ntc_buff, 3);

	HAL_UART_Transmit(&huart5, Lora_Buf, sizeof(Lora_Buf), 1000);
}
