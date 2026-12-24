/*
 * sensor.h
 *
 *  Kartin kendi girisleri: NTC'ler, analog girisler ve teker sensorleri
 */

#ifndef INC_SENSOR_H_
#define INC_SENSOR_H_

#include "main.h"
#include "cmsis_os.h"

#define ANALOG_SAYISI     8
#define NTC_SAYISI        3

#define TEKER_CEVRESI     1.4765f	// m (0.47 m cap)
#define TEKER_MIN_MS      35		// ~150 km/h, daha kisa gelen pulse'lar gurultu
#define TEKER_DURDU_MS    3000		// Bu sure pulse gelmezse hiz 0

/*
 * 1 -> batarya isininca roleler ceker (55 derecede 1., 70 derecede 2. role).
 * Yeni kartta rolelere ne baglandigi belli olmadan acma.
 */
#define ROLE_KORUMA       0
#define ROLE1_SICAKLIK    55
#define ROLE2_SICAKLIK    70
#define HISTEREZIS        5

typedef struct{
	float Analog[ANALOG_SAYISI]; // ADC_IN_0..3 ve ADC_IN_8..11, pindeki gerilim (V)
	int NTC[NTC_SAYISI]; // C, sensor takili degilse 0
	int NTC_Max;
	int hiz; // km/h
} Sensor_DataTypeDef;

extern Sensor_DataTypeDef Sensor; // veriMutex ile kullan

void Sensor_Oku(void);
int Thermistor(int analogValue);
void Teker_Pulse(uint16_t GPIO_Pin);
void Role_Kontrol(int sicaklik);

#endif /* INC_SENSOR_H_ */
