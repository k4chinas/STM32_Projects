/*
 * Speed_PI.h
 *
 *  Created on: Jan 29, 2025
 */

#ifndef INC_SPEED_PI_H_
#define INC_SPEED_PI_H_

#include "main.h"
#include <Motor_Control.h>

/*
 * 1 -> pot hiz referansi verir, duty'i PI hesaplar
 * 0 -> pot dogrudan duty verir
 * PI kazanclari motorda denenip ayarlanmadan 1 yapilmamali.
 */
#define HIZ_KONTROL 0

//Motor degerleri ornek, olculen degerlerle degistirilmeli
#define Inductance 31.0f // Motor winding inductance (L)
#define Resistance 69.0f // Motor winding resistance (R)
#define Inertia 12.0f // Motor inertia of Rotor
#define Damping 21.0f // Damping coefficent
#define Maximum_RPM_Load 31.0f //hız tork eğrisinde maksimum yükteki rpm değeri

#define RPM_MAX 495.0f // Pot sonuna kadar acikken istenen hiz
#define PI_PERIOD 10 // HizTask'in calisma araligi (ms)
#define ERROR_MIN 50.0f // Dusuk hizda kazanc cok buyumesin diye alt sinir (rpm)

typedef struct{
	float E_Tao;
	float M_Tao;
	float T_Tao;

	float Kp_Max;
	float Kp_Min;
	float Kp;

	float Ki_Max;
	float Ki_Min;
	float Ki;

	float Error;
	float Error_Max;
	float Error_Integral;

	float Rpm_Ref;
	int Output;
}PI_HandleTypeDef;

extern PI_HandleTypeDef sPI_HandleTypeDef;

void PI_Algorithm(PI_HandleTypeDef *pi);
void PI_Reset(PI_HandleTypeDef *pi);
float Get_Tao(PI_HandleTypeDef *pi);

float Get_Kp_Max(float Max_duty, float Max_error);
float Get_Kp_Min(float Max_duty, float Max_error);
float Get_Ki_Max(float Kp_max,float Total_Tao);
float Get_Ki_Min(float Ki_max);
float Get_Error_Max(float rpm_ref);

int Get_Adaptive_PI(PI_HandleTypeDef *pi, float rpm_ref, float rpm_measured, float *Kp, float *Ki);

#endif /* INC_SPEED_PI_H_ */
