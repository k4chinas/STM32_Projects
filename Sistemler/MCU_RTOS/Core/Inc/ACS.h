/*
 * ACS.h
 *
 *  Created on: Jan 15, 2025
 */

#ifndef INC_ACS_H_
#define INC_ACS_H_

#include "main.h"
#include "stdint.h"

#define VREF 3.3f			// ADC referansi
#define ACS_CUTOFF 0.5f		// Bu akimin (A) altini gurultu sayip 0 yapiyoruz

/*
 * B: cift yonlu (0 A'de cikis Vcc/2), U: tek yonlu (0 A'de cikis 0.12*Vcc)
 * Vcc: sensorun beslemesi, adc: 12 bit ADC degeri, donus: Amper
 */
float ACS758LCB_050B(float Vcc, uint32_t adc);
float ACS758LCB_050U(float Vcc, uint32_t adc);

float ACS758LCB_100B(float Vcc, uint32_t adc);
float ACS758LCB_100U(float Vcc, uint32_t adc);

float ACS758KCB_150B(float Vcc, uint32_t adc);
float ACS758KCB_150U(float Vcc, uint32_t adc);

float ACS758ECB_200B(float Vcc, uint32_t adc);
float ACS758ECB_200U(float Vcc, uint32_t adc);

#endif /* INC_ACS_H_ */
