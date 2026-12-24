/*
 * data.h
 *
 *  Created on: Apr 14, 2023
 */

#ifndef INC_DATA_H_
#define INC_DATA_H_

#include "main.h"
#include "lwgps/lwgps.h"

#define BMS_SIZE    104		// '$' ile baslayip '#' ile biten ASCII paket
#define FC_SIZE     8		// ilk byte her zaman 0
#define JOULE_SIZE  19		// ';' ile biten ASCII paket
#define HUCRE_SAYISI 13
#define BATARYA_WH  1400	// tam dolu bataryanin enerjisi

/* Ekrana ve LoRa'ya giden degerler, hepsi '\0' ile bitiyor */
extern char S_voltages[HUCRE_SAYISI][5];
extern char S_total_voltage[6];
extern char S_watt_hour[9];
extern char S_watt[8];
extern char S_max_temperature[3];
extern char S_soc[7];
extern char S_speed[4];
extern char S_current[8];
extern char S_KE[6];

extern char S_FCV[6];
extern char S_FCS[4];
extern char S_FCA[6];
extern char S_FC12V[6];
extern char S_FCIS[4];
extern char S_FCW[8];

extern char S_JoulemeterVBUS[6];
extern char S_JoulemeterCurrent[6];
extern char S_JoulemeterWH[7];

extern char ntc_buff[4];
extern char lon_buff[10];
extern char lat_buff[10];

extern uint8_t F_SOC;
extern uint8_t F_MaxTemp;
extern uint8_t F_Speed;
extern int kalan_e;

/* main.c'den gelenler */
extern uint8_t Rx_data[BMS_SIZE];
extern uint8_t FC_Data[FC_SIZE];
extern uint8_t JouleData[JOULE_SIZE];
extern volatile int speed;
extern lwgps_t gps;

void DATA(void);

#endif /* INC_DATA_H_ */
