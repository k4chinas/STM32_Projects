/*
 * Speed_PI.h
 */

#ifndef INC_MCU_INC_SPEED_PI_H_
#define INC_MCU_INC_SPEED_PI_H_

#include "main.h"
#include <MCU_Inc/FOC.h>

/* Mekanik degerler ornek, arac uzerinde olculup degistirilmeli */
#define MOTOR_J 0.05f			// Rotor + teker ataleti (kg.m2)
#define MOTOR_B 0.02f			// Surtunme katsayisi (Nm.s/rad)

#define ERROR_MAX 50.0f			// Hata bunun ustundeyken kazanc en buyuk (rpm)
#define KP_MAX_ORAN 1.0f		// ERROR_MAX kadar hatada istenen akimin IQ_MAX'a orani
#define KP_MIN_ORAN 0.5f		// Referansa gelince kazanc yariya iniyor

typedef struct{
	float E_Tao; // Elektriksel zaman sabiti L/R (s)
	float M_Tao; // Mekanik zaman sabiti J/B (s)
	float T_Tao;

	float Kp_Max;
	float Kp_Min;
	float Ki_Max;
} Adaptif_TypeDef;

extern Adaptif_TypeDef sAdaptif;

void Speed_PI_Init(void);
void Calculate_Tao(Adaptif_TypeDef *ad);
void Adaptive_Gain(Adaptif_TypeDef *ad, PI_HandleTypeDef *pi, float error);
void Speed_Loop(void);

#endif /* INC_MCU_INC_SPEED_PI_H_ */
