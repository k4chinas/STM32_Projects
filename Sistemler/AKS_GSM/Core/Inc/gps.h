/*
 * gps.h
 *
 *  NEO-6M, UART4 (PD1 TX, PD0 RX), 9600 baud NMEA
 */

#ifndef INC_GPS_H_
#define INC_GPS_H_

#include "main.h"
#include "cmsis_os.h"

#define GPS_OMRU 3000 // Bu sure (ms) konum gelmezse veri kullanilmaz

typedef struct{
	double lon;
	double lat;
	float yukseklik; // m
	float hiz; // km/h
	uint8_t saat; // UTC
	uint8_t dakika;
	uint8_t saniye;

	uint8_t online;
	uint32_t son_veri;
} GPS_DataTypeDef;

extern GPS_DataTypeDef GPS; // veriMutex ile kullan

void GPS_Basla(void);
void GPS_Isle(uint8_t bayt);
void GPS_Kontrol(void);
void GPS_RxCallback(void);
void GPS_ErrorCallback(void);

#endif /* INC_GPS_H_ */
