/*
 * gps.c
 *
 *  Baytlar kesmede kuyruga atiliyor, gpsTask NMEA satirlarini lwgps ile cozuyor
 */

#include "gps.h"
#include "lwgps/lwgps.h"

extern UART_HandleTypeDef huart4;
extern osMessageQueueId_t gpsQueueHandle;
extern osMutexId_t veriMutexHandle;

GPS_DataTypeDef GPS;

static lwgps_t gps;
static uint8_t gps_bayt;

void GPS_Basla(void){
	lwgps_init(&gps);
	HAL_UART_Receive_IT(&huart4, &gps_bayt, 1);
}

void GPS_RxCallback(void){
	osMessageQueuePut(gpsQueueHandle, &gps_bayt, 0, 0); //Doluysa bayt atlanir, satir checksum'dan gecmez
	HAL_UART_Receive_IT(&huart4, &gps_bayt, 1);
}

void GPS_ErrorCallback(void){
	HAL_UART_Receive_IT(&huart4, &gps_bayt, 1);
}

/*
 * Satir bitince konum gecerliyse GPS yapisina yazilir
 */
void GPS_Isle(uint8_t bayt){
	lwgps_process(&gps, &bayt, 1);
	if((bayt != '\n') || (gps.fix == 0) || !gps.is_valid){
		return;
	}

	osMutexAcquire(veriMutexHandle, osWaitForever);
	GPS.lon = gps.longitude;
	GPS.lat = gps.latitude;
	GPS.yukseklik = gps.altitude;
	GPS.hiz = gps.speed * 1.852f; //knot -> km/h
	GPS.saat = gps.hours;
	GPS.dakika = gps.minutes;
	GPS.saniye = gps.seconds;
	GPS.online = 1;
	GPS.son_veri = HAL_GetTick();
	osMutexRelease(veriMutexHandle);
}

void GPS_Kontrol(void){
	osMutexAcquire(veriMutexHandle, osWaitForever);
	if((HAL_GetTick() - GPS.son_veri) > GPS_OMRU){
		GPS.online = 0;
	}
	osMutexRelease(veriMutexHandle);
}
