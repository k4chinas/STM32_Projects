/*
 * Speed_PI.c
 *
 *  Created on: Jan 29, 2025
 *
 *  Adaptif hiz PI kontrolu. Hata buyukken Kp/Ki buyuk, referansa yaklastikca kucuk.
 */

#include <Speed_PI.h>
#include <Motor_Control.h>
#include <math.h>

extern Motor_TypeDef sMotor_TypeDef;
extern Duty_TypeDef sDuty_TypeDef;

/*
 * HizTask icinden PI_PERIOD'da bir cagriliyor.
 */
void PI_Algorithm(PI_HandleTypeDef *pi){
	pi->T_Tao = Get_Tao(pi);
	pi->Error_Max = Get_Error_Max(pi->Rpm_Ref);

	pi->Kp_Max = Get_Kp_Max(sDuty_TypeDef.Duty_Max, pi->Error_Max);
	pi->Kp_Min = Get_Kp_Min(sDuty_TypeDef.Duty_Max, pi->Error_Max);

	pi->Ki_Max = Get_Ki_Max(pi->Kp_Max, pi->T_Tao);
	pi->Ki_Min = Get_Ki_Min(pi->Ki_Max);

	pi->Output = Get_Adaptive_PI(pi, pi->Rpm_Ref, sMotor_TypeDef.F_Rpm, &pi->Kp, &pi->Ki);
	sDuty_TypeDef.I_Duty = pi->Output;
}

/*
 * Gaz birakilinca eski integral bir sonraki kalkisa kalmasin
 */
void PI_Reset(PI_HandleTypeDef *pi){
	pi->Error_Integral = 0;
	pi->Output = 0;
}

float Get_Tao(PI_HandleTypeDef *pi){
	pi->E_Tao = Inductance / Resistance;
	pi->M_Tao = Inertia / Damping;
	return pi->E_Tao + pi->M_Tao;
}

float Get_Kp_Max(float Max_duty, float Max_error){
	float b = 0.6f; // between 0.5-0.8
	return (b * Max_duty) / Max_error;
}

float Get_Kp_Min(float Max_duty, float Max_error){
	float a = 0.08f; // between 0.05-0.1
	return (a * Max_duty) / Max_error;
}

float Get_Ki_Max(float Kp_max,float Total_Tao){
	return Kp_max / Total_Tao;
}

// Ki'yi de Kp kadar kucultunce motor referansin son kismina cok yavas geliyordu
float Get_Ki_Min(float Ki_max){
	return 0.5f * Ki_max;
}

float Get_Error_Max(float rpm_ref){
	float Max_Error = rpm_ref - Maximum_RPM_Load;
	if(Max_Error < ERROR_MIN){
		Max_Error = ERROR_MIN;
	}
	return Max_Error;
}

int Get_Adaptive_PI(PI_HandleTypeDef *pi, float rpm_ref, float rpm_measured, float *Kp, float *Ki){
	float Max_Duty = sDuty_TypeDef.Duty_Max;
	float Ts = PI_PERIOD / 1000.0f;
	float Output;
	float Oran;

	// 1. Hata ve hatanin maksimuma orani
	pi->Error = rpm_ref - rpm_measured;
	Oran = fabsf(pi->Error) / pi->Error_Max;
	if(Oran > 1.0f){
		Oran = 1.0f;
	}

	// 2. Kazanclar
	*Kp = pi->Kp_Min + ((pi->Kp_Max - pi->Kp_Min) * Oran);
	*Ki = pi->Ki_Min + ((pi->Ki_Max - pi->Ki_Min) * Oran);

	// 3. İntegral terimi. Ki degistigi icin integralin icine carpilmis olarak giriyor
	pi->Error_Integral += *Ki * pi->Error * Ts;

	// 4. PI çıkışı hesaplama
	Output = (*Kp * pi->Error) + pi->Error_Integral;

	// 5. Çıkış sınırlandırma (anti-windup)
	if(Output > Max_Duty){
		if(pi->Error > 0){
			pi->Error_Integral -= *Ki * pi->Error * Ts; // İntegral terimi geri al
		}
		Output = Max_Duty;
	}
	else if(Output < 0){
		if(pi->Error < 0){
			pi->Error_Integral -= *Ki * pi->Error * Ts;
		}
		Output = 0;
	}
	return (int)Output;
}
