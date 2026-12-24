/*
 * nextion.c
 *
 *  Created on: Apr 14, 2023
 */

#include "nextion.h"
#include "data.h"
#include <stdio.h>

static uint8_t Cmd_End[3] = {0xFF, 0xFF, 0xFF};

void NEXTION_SendString(const char *ID, const char *string)
{
	char buf[50];
	int len = snprintf(buf, sizeof(buf), "%s.txt=\"%s\"", ID, string);
	if(len >= (int)sizeof(buf)) return;

	HAL_UART_Transmit(&huart1, (uint8_t *)buf, len, 1000);
	HAL_UART_Transmit(&huart1, Cmd_End, 3, 100);
}

void Nextion(void){
	char id[12];

	NEXTION_SendString("bps", S_max_temperature);
	NEXTION_SendString("hiz", S_speed);
	NEXTION_SendString("soc", S_soc);
	NEXTION_SendString("dc12v", S_FC12V);
	NEXTION_SendString("mhts", ntc_buff);
	NEXTION_SendString("ke", S_KE);

	for(int i = 0; i < HUCRE_SAYISI; i++){
		snprintf(id, sizeof(id), "voltage%d", i + 1);
		NEXTION_SendString(id, S_voltages[i]);
	}

	NEXTION_SendString("bv", S_total_voltage);
	NEXTION_SendString("bwh", S_watt_hour);
	NEXTION_SendString("bw", S_watt);
	NEXTION_SendString("ba", S_current);
	NEXTION_SendString("yps", S_FCS);
	NEXTION_SendString("ypv", S_FCV);
	NEXTION_SendString("ypa", S_FCA);
	NEXTION_SendString("ypw", S_FCW);
	NEXTION_SendString("ypsis", S_FCIS);
	NEXTION_SendString("eysv", S_JoulemeterVBUS);
	NEXTION_SendString("eysa", S_JoulemeterCurrent);
	NEXTION_SendString("eysw", S_JoulemeterWH);
}
