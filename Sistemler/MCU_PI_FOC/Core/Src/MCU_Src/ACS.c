/*
 * ACS.c
 *
 *  Created on: Jan 15, 2025
 */

#include <MCU_Inc/ACS.h>
#include <math.h>

#define OFFSET_B 0.5f
#define OFFSET_U 0.12f

/*
 * sens: datasheetteki 5V hassasiyeti (mV/A)
 * Sensor ratiometric, besleme 3.3V olunca hassasiyet de Vcc/5 oraninda dusuyor.
 */
static float ACS758_Hesapla(float Vcc, uint32_t adc, float sens, float offset){
	float voltage = (adc * VREF) / 4095.0f;
	float factor = (sens / 1000.0f) * (Vcc / 5.0f);
	float current = (voltage - (offset * Vcc)) / factor;

	if(fabsf(current) < ACS_CUTOFF){
		current = 0;
	}
	return current;
}

float ACS758LCB_050B(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 40.0f, OFFSET_B);
}
float ACS758LCB_050U(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 60.0f, OFFSET_U);
}

float ACS758LCB_100B(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 20.0f, OFFSET_B);
}
float ACS758LCB_100U(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 40.0f, OFFSET_U);
}

float ACS758KCB_150B(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 13.3f, OFFSET_B);
}
float ACS758KCB_150U(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 26.7f, OFFSET_U);
}

float ACS758ECB_200B(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 10.0f, OFFSET_B);
}
float ACS758ECB_200U(float Vcc, uint32_t adc){
	return ACS758_Hesapla(Vcc, adc, 20.0f, OFFSET_U);
}
