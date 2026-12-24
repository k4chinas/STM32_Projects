/*
 * FOC.c
 *
 *  Created on: Jul 21, 2025
 *
 *  Hiz PI -> Iq_Ref
 *  Akim -> Clarke -> Park -> PI -> Ters Park -> SVPWM -> 6 PWM
 */

#include <MCU_Inc/FOC.h>
#include <MCU_Inc/Speed_PI.h>
#include "math.h"

/*
 * Kazanclar motor degerlerinden: Kp = L*w, Ki = R*w (w: akim dongusunun bant genisligi)
 */
void FOC_Init(void){
	const float w = 2.0f * PI_F * 400.0f;

	sFOC.PI_D.Kp = MOTOR_L * w;
	sFOC.PI_D.Ki = MOTOR_R * w;
	sFOC.PI_Q.Kp = MOTOR_L * w;
	sFOC.PI_Q.Ki = MOTOR_R * w;

	Speed_PI_Init();
	FOC_Reset();
}

/*
 * Motor donerken tekrar calistirilirsa akim sicramasin diye Vq integrali
 * o hizdaki zit EMK'dan basliyor.
 */
void FOC_Reset(void){
	sFOC.Id_Ref = 0;
	sFOC.Iq_Ref = 0;
	sFOC.PI_D.Integral = 0;
	sFOC.PI_Q.Integral = sMCU_TypeDef.Motor.F_Rpm * MOTOR_KE;
	sPI.Integral = 0;
	sMCU_TypeDef.Count.Speed_Counter = 0;
}

void Clarke_Transform(Current_TypeDef *cr, FOC_HandleTypeDef *FOC){
	FOC->Current_Alpha = ((2.0f * cr->F_Current_A) - cr->F_Current_B - cr->F_Current_C) / 3.0f;
	FOC->Current_Beta  = (cr->F_Current_B - cr->F_Current_C) / SQRT3;
}

void Park_Transform(FOC_HandleTypeDef *FOC, float s, float c){
	FOC->Id = (FOC->Current_Alpha * c) + (FOC->Current_Beta * s);
	FOC->Iq = (-FOC->Current_Alpha * s) + (FOC->Current_Beta * c);
}

/*
 * Cikis sinira dayaninca integral durur (anti-windup)
 */
float PI_Control(PI_HandleTypeDef *pi, float reference, float measure, float ts){
	float Out;
	float Adim;

	pi->Error = reference - measure;
	Adim = pi->Ki * pi->Error * ts;
	Out = (pi->Kp * pi->Error) + pi->Integral + Adim;

	if(Out > pi->Limit_Max){
		Out = pi->Limit_Max;
		if(Adim < 0) pi->Integral += Adim;
	}
	else if(Out < pi->Limit_Min){
		Out = pi->Limit_Min;
		if(Adim > 0) pi->Integral += Adim;
	}
	else{
		pi->Integral += Adim;
	}
	return Out;
}

void Inverse_Park_Transform(FOC_HandleTypeDef *FOC, float s, float c){
	FOC->Valpha = (FOC->Vd * c) - (FOC->Vq * s);
	FOC->Vbeta = (FOC->Vd * s) + (FOC->Vq * c);
}

/*
 * Ta, Tb, Tc: ust anahtarlarin acik kalma orani (0-1)
 */
void SVPWM_Calculate(FOC_HandleTypeDef *FOC, float Vdc){
	float Vref;
	float angle;
	int sector;
	float T0,T1,T2;
	float Alpha;
	float Vindex;

	//Faz tepe gerilimi en fazla Vdc/sqrt(3) olabilir
	Vref = sqrtf((FOC->Valpha * FOC->Valpha) + (FOC->Vbeta * FOC->Vbeta));
	Vindex = (SQRT3 * Vref) / Vdc;
	if(Vindex > DUTY_LIMIT) Vindex = DUTY_LIMIT;

	angle = atan2f(FOC->Vbeta, FOC->Valpha);
	if(angle < 0) angle += 2.0f * PI_F; // açıyı 0–2pi aralığına getir
	sector = (int)(angle / (PI_F / 3.0f)) + 1;
	if(sector > 6) sector = 6;

	Alpha = angle - ((sector - 1) * (PI_F / 3.0f));

	T1 = Vindex * sinf((PI_F / 3.0f) - Alpha);
	T2 = Vindex * sinf(Alpha);
	T0 = 1.0f - T1 - T2;
	if(T0 < 0) T0 = 0;

	switch(sector){
	case 1:
		FOC->Ta = T1 + T2 + (T0 / 2);
		FOC->Tb = T2 + (T0 / 2);
		FOC->Tc = T0 / 2;
		break;
	case 2:
		FOC->Ta = T1 + (T0 / 2);
		FOC->Tb = T1 + T2 + (T0 / 2);
		FOC->Tc = T0 / 2;
		break;
	case 3:
		FOC->Ta = T0 / 2;
		FOC->Tb = T1 + T2 + (T0 / 2);
		FOC->Tc = T2 + (T0 / 2);
		break;
	case 4:
		FOC->Ta = T0 / 2;
		FOC->Tb = T1 + (T0 / 2);
		FOC->Tc = T1 + T2 + (T0 / 2);
		break;
	case 5:
		FOC->Ta = T2 + (T0 / 2);
		FOC->Tb = T0 / 2;
		FOC->Tc = T1 + T2 + (T0 / 2);
		break;
	default:
		FOC->Ta = T1 + T2 + (T0 / 2);
		FOC->Tb = T0 / 2;
		FOC->Tc = T1 + (T0 / 2);
		break;
	}
}

/*
 * ADC kesmesinden 10 kHz'de cagriliyor
 */
void FOC_Algorithm(void){
	float aci = sMCU_TypeDef.Hall.Degree * (PI_F / 180.0f);
	float s = sinf(aci);
	float c = cosf(aci);
	float Vdc = sMCU_TypeDef.Voltage.Voltage;
	float Vmax = (Vdc / SQRT3) * DUTY_LIMIT;

	if(++sMCU_TypeDef.Count.Speed_Counter >= SPEED_DIV){
		sMCU_TypeDef.Count.Speed_Counter = 0;
		Speed_Loop();
	}

	Clarke_Transform(&sMCU_TypeDef.Current, &sFOC);
	Park_Transform(&sFOC, s, c);

	sFOC.PI_D.Limit_Max = Vmax;
	sFOC.PI_D.Limit_Min = -Vmax;
	sFOC.PI_Q.Limit_Max = Vmax;
	sFOC.PI_Q.Limit_Min = -Vmax;
	sFOC.Vd = PI_Control(&sFOC.PI_D, sFOC.Id_Ref, sFOC.Id, FOC_TS);
	sFOC.Vq = PI_Control(&sFOC.PI_Q, sFOC.Iq_Ref, sFOC.Iq, FOC_TS);

	Inverse_Park_Transform(&sFOC, s, c);
	SVPWM_Calculate(&sFOC, Vdc);
	FOC_PWM(sFOC.Ta, sFOC.Tb, sFOC.Tc);
}

/*
 * Ust kanal PWM1, alt kanal PWM2 (tersi). Ust kanal DEAD_TIME/2 erken kapanip
 * alt kanal DEAD_TIME/2 gec aciliyor, ikisi hic birlikte acik kalmiyor.
 */
static void Faz_PWM(float duty, volatile uint32_t *CCR_H, volatile uint32_t *CCR_L){
	int ARR = TIM8->ARR;
	int orta = (int)(duty * ARR);
	int H = orta - (DEAD_TIME / 2);
	int L = orta + (DEAD_TIME / 2);

	if(H < 0) H = 0;
	if(L > ARR + 1) L = ARR + 1; //Alt kanal hic acilmaz
	*CCR_H = H;
	*CCR_L = L;
}

void FOC_PWM(float Ta, float Tb, float Tc){
	Faz_PWM(Ta, &TIM8->CCR1, &TIM8->CCR2); // HIGH A - LOW A
	Faz_PWM(Tb, &TIM8->CCR3, &TIM1->CCR1); // HIGH B - LOW B
	Faz_PWM(Tc, &TIM1->CCR2, &TIM1->CCR3); // HIGH C - LOW C
}

/*
 * B fazinin ustu TIM8'de, alti TIM1'de. Bu yuzden iki sayac ayni anda baslamali,
 * HAL_TIM_PWM_Start ayri ayri baslattigi icin burada kullanilmadi.
 */
void FOC_PWM_Init(void){
	FOC_PWM_Stop();
	FOC_PWM(0.5f, 0.5f, 0.5f);

	TIM8->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E;
	TIM1->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E;
	TIM8->EGR = TIM_EGR_UG;
	TIM1->EGR = TIM_EGR_UG;

	__disable_irq();
	TIM8->CNT = 0;
	TIM1->CNT = 0;
	TIM8->CR1 |= TIM_CR1_CEN;
	TIM1->CR1 |= TIM_CR1_CEN;
	__enable_irq();
}

void FOC_PWM_Start(void){
	TIM8->BDTR |= TIM_BDTR_MOE;
	TIM1->BDTR |= TIM_BDTR_MOE;
}

/*
 * MOE kapaninca 6 cikis da 0'a cekiliyor (OSSI acik), motor bosta doner
 */
void FOC_PWM_Stop(void){
	TIM8->BDTR &= ~TIM_BDTR_MOE;
	TIM1->BDTR &= ~TIM_BDTR_MOE;
}
