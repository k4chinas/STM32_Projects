/*
 * Speed_PI.c
 *
 *  Adaptif hiz PI'si. Cikisi q ekseni akim referansi, akimi FOC.c'deki PI'lar tutuyor.
 */

#include <MCU_Inc/Speed_PI.h>
#include "math.h"

void Speed_PI_Init(void){
	Calculate_Tao(&sAdaptif);
	sAdaptif.Kp_Max = (KP_MAX_ORAN * IQ_MAX) / ERROR_MAX;
	sAdaptif.Kp_Min = (KP_MIN_ORAN * IQ_MAX) / ERROR_MAX;
	sAdaptif.Ki_Max = sAdaptif.Kp_Max / sAdaptif.T_Tao;

	sPI.Limit_Max = IQ_MAX;
	sPI.Limit_Min = 0; //Negatif olursa motor fren yapip beslemeye enerji basar
	Adaptive_Gain(&sAdaptif, &sPI, 0);
}

void Calculate_Tao(Adaptif_TypeDef *ad){
	ad->E_Tao = MOTOR_L / MOTOR_R;
	ad->M_Tao = MOTOR_J / MOTOR_B;
	ad->T_Tao = ad->E_Tao + ad->M_Tao;
}

/*
 * Hata buyukken Kp buyuk, Ki kucuk. Kalkista integral dolmadigi icin asma azaliyor.
 * Referansa yaklastikca Kp kuculuyor, Ki buyuyup kalan hatayi kapatiyor.
 */
void Adaptive_Gain(Adaptif_TypeDef *ad, PI_HandleTypeDef *pi, float error){
	float Oran = fabsf(error) / ERROR_MAX;

	if(Oran > 1.0f){
		Oran = 1.0f;
	}
	pi->Kp = ad->Kp_Min + ((ad->Kp_Max - ad->Kp_Min) * Oran);
	pi->Ki = ad->Ki_Max * (1.0f - Oran);
}

/*
 * Hiz dongusu, FOC kesmesinden 100 Hz'de cagriliyor. Geri yonde isaretler ters.
 */
void Speed_Loop(void){
	float yon = (sMCU_TypeDef.Status.forward == 1) ? 1.0f : -1.0f;
	float rpm = yon * sMCU_TypeDef.Motor.F_Rpm;

	Adaptive_Gain(&sAdaptif, &sPI, sMCU_TypeDef.Pot.Rpm_Ref - rpm);
	sFOC.Iq_Ref = yon * PI_Control(&sPI, sMCU_TypeDef.Pot.Rpm_Ref, rpm, SPEED_TS);
}
