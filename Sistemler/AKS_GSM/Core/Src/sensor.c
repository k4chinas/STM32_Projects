/*
 * sensor.c
 *
 *  Kartin kendi girisleri: NTC'ler, analog girisler ve teker sensorleri
 */

#include "sensor.h"
#include <math.h>

extern ADC_HandleTypeDef hadc1;
extern osMutexId_t veriMutexHandle;

Sensor_DataTypeDef Sensor;

static const uint32_t analog_kanal[ANALOG_SAYISI] = {
		ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_3,
		ADC_CHANNEL_10, ADC_CHANNEL_11, ADC_CHANNEL_12, ADC_CHANNEL_13
};
static const uint32_t ntc_kanal[NTC_SAYISI] = { ADC_CHANNEL_14, ADC_CHANNEL_15, ADC_CHANNEL_9 };

static volatile uint32_t pulse1_time, pulse2_time;
static volatile int teker_hiz = 0;

static int ADC_Read(uint32_t kanal){
	ADC_ChannelConfTypeDef sConfig = {0};
	int val = 0;

	sConfig.Channel = kanal;
	sConfig.Rank = 1;
	sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
	HAL_ADC_ConfigChannel(&hadc1, &sConfig);

	HAL_ADC_Start(&hadc1);
	if(HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) val = HAL_ADC_GetValue(&hadc1);
	HAL_ADC_Stop(&hadc1);
	return val;
}

/* NTC ustte, 10k altta. Sensor takili degilse pin 0'a cekiliyor.
 * Kisa devrede adc 4095 olur, sinirlaninca cok yuksek sicaklik cikar. */
int Thermistor(int analogValue){
	if(analogValue < 20) return 0;
	if(analogValue > 4080) analogValue = 4080;

	double R = 10000.0 * (4095.0 / analogValue - 1.0);
	double t = log(R);
	t = 1.0 / (0.001129148 + (0.000234125 + (0.0000000876741 * t * t)) * t);
	t = t - 273.15;

	if(t < 0) t = 0;
	if(t > 255) t = 255;
	return (int)t;
}

/*
 * Iki tekerde birer sensor var, turda bir pulse. Kesmeden cagriliyor.
 */
void Teker_Pulse(uint16_t GPIO_Pin){
	uint32_t now = HAL_GetTick();
	uint32_t dt;

	if(GPIO_Pin == HALL_1_Pin){
		dt = now - pulse1_time;
		if(dt < TEKER_MIN_MS) return;
		pulse1_time = now;
	}
	else if(GPIO_Pin == HALL_2_Pin){
		dt = now - pulse2_time;
		if(dt < TEKER_MIN_MS) return;
		pulse2_time = now;
	}
	else return;

	teker_hiz = (int)(TEKER_CEVRESI * 3600.0f / dt); // m/ms -> km/h
}

static void Hiz_Kontrol(void){
	//Zamanlar kesmede degisebildigi icin once kopyasi aliniyor
	uint32_t t1 = pulse1_time;
	uint32_t t2 = pulse2_time;
	uint32_t now = HAL_GetTick();

	if(((now - t1) > TEKER_DURDU_MS) && ((now - t2) > TEKER_DURDU_MS)){
		teker_hiz = 0;
	}
}

/*
 * Olcumler once yerel degiskene aliniyor ki mutex uzun sure tutulmasin
 */
void Sensor_Oku(void){
	Sensor_DataTypeDef s;

	for(int i = 0; i < ANALOG_SAYISI; i++){
		s.Analog[i] = ADC_Read(analog_kanal[i]) * 3.3f / 4095.0f;
	}

	s.NTC_Max = 0;
	for(int i = 0; i < NTC_SAYISI; i++){
		s.NTC[i] = Thermistor(ADC_Read(ntc_kanal[i]));
		if(s.NTC[i] > s.NTC_Max) s.NTC_Max = s.NTC[i];
	}

	Hiz_Kontrol();
	s.hiz = teker_hiz;

	osMutexAcquire(veriMutexHandle, osWaitForever);
	Sensor = s;
	osMutexRelease(veriMutexHandle);

#if ROLE_KORUMA
	Role_Kontrol(s.NTC_Max);
#endif
}

/* Sinirda surekli acilip kapanmasin diye 5 derece altinda birakir */
void Role_Kontrol(int sicaklik){
	static uint8_t role = 0;

	if(sicaklik >= ROLE2_SICAKLIK) role = 2;
	else if(sicaklik >= ROLE1_SICAKLIK && role == 0) role = 1;

	if(role == 2 && sicaklik < ROLE2_SICAKLIK - HISTEREZIS) role = 1;
	if(role == 1 && sicaklik < ROLE1_SICAKLIK - HISTEREZIS) role = 0;

	HAL_GPIO_WritePin(RELAY_1_GPIO_Port, RELAY_1_Pin, (role >= 1) ? GPIO_PIN_SET : GPIO_PIN_RESET);
	HAL_GPIO_WritePin(RELAY_2_GPIO_Port, RELAY_2_Pin, (role == 2) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
