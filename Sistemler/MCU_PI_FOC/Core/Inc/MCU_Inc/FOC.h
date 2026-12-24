/*
 * FOC.h
 *
 *  Created on: Jul 21, 2025
 */

#ifndef INC_MCU_INC_FOC_H_
#define INC_MCU_INC_FOC_H_

#include "main.h"
#include "stdint.h"

#define SQRT3 1.7320508f
#define PI_F 3.1415927f

/* Motor ve kart degerleri. Ornek degerler, motorda olculup degistirilmeli */
#define POLE_PAIRS 28			// Motor 56 kutuplu
#define MOTOR_R 0.10f			// Faz direnci (Ohm)
#define MOTOR_L 0.00020f		// Faz enduktansi (H)
#define MOTOR_KE 0.056f			// Faz tepe gerilimi / rpm (V)
#define HALL_OFFSET 240.0f		// Hall kodu 5 iken rotorun A fazina gore acisi (derece)
#define WHEEL_DIAMETER 0.56f	// Teker capi (m)

/* Sinirlar */
#define RPM_MAX 495.0f
#define IQ_MAX 20.0f			// Istenebilecek en buyuk akim (A)
#define CURRENT_MAX 40.0f		// Asiri akim, sistem kapanir (A)
#define VDC_MIN 20.0f			// Bu gerilimin altinda calismaz (V)
#define VDC_MAX 63.3f			// ADC 4095 iken besleme gerilimi (100k / 5.5k bolucu)
#define POT_ON 60
#define POT_OFF 30
#define STOP_TIME 300			// Hall bu sure (ms) degismezse motor durmus demektir

/* Zamanlama. TIM1/TIM8 center aligned, 20 kHz PWM. FOC her 2 periyotta bir calisiyor */
#define FOC_TS 0.0001f			// 10 kHz
#define SPEED_DIV 100			// Hiz PI'si 10000/100 = 100 Hz
#define SPEED_TS (FOC_TS * SPEED_DIV)
#define DEAD_TIME 180			// 1 us (180 MHz)
#define DUTY_LIMIT 0.95f

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim8;

typedef struct{
	float Kp;
	float Ki;
	float Integral;
	float Limit_Max;
	float Limit_Min;
	float Error;
}PI_HandleTypeDef;

typedef struct{
	float Current_Alpha;
	float Current_Beta;

	float Id;
	float Iq;

	float Id_Ref;
	float Iq_Ref;

	PI_HandleTypeDef PI_D; // d ve q eksenlerinin integralleri ayri
	PI_HandleTypeDef PI_Q;

	float Vd;
	float Vq;

	float Valpha;
	float Vbeta;

	float Ta; // Faz duty'leri, 0-1 arasi
	float Tb;
	float Tc;
}FOC_HandleTypeDef;

typedef struct{
	uint8_t enable; // 1 -> enable on, 0 -> enable off
	uint8_t forward;	// 1 -> forward, 0 -> reverse
	uint8_t pot; 	// 1 -> pot on, 0 -> pot off
	uint8_t current; // 0 -> normal, 1 -> asiri akim (enable kapatilana kadar kalir)

	uint8_t system; // 1 -> system on, 0 -> system off
	uint8_t rpm_flag; // 1 -> motor running, 0 -> motor stop
}Status_TypeDef;

typedef struct{
	uint32_t Current_Adc[3]; //All Phase Current Reading Buffer for ADC DMA.
	float F_Current_A; // Phase A Current Value.
	float F_Current_B; // Phase B Current Value.
	float F_Current_C; // Phase C Current Value.
	uint8_t Over_Counter; // Ust uste kac kere sinir asildi
}Current_TypeDef;

typedef struct{
	float F_Rpm; // Motor hizi, ileri yon +, geri yon -
	float F_Speed; //Vehicle Speed Value Km/h.
	int8_t Dir; // Hall sirasindan bulunan yon: 1, -1
	uint8_t Motor_States; // Hall kodu, 1-6 arasi. 0 ve 7 hatali.
	uint8_t Motor_States_Last;
}Motor_TypeDef;

typedef struct{
	uint32_t Change_Time; // Hall'in son degistigi an (us)
	uint32_t Change_Tick; // Ayni an (ms), durma kontrolu icin
	uint32_t Step_Time[6]; // Son 6 hall adiminin zamani (us)
	uint8_t Step_Index;
	uint32_t Turn_Gap; // Son 6 adimin (bir elektriksel tur) suresi (us)
	int Step; // Ayni yonde kac hall adimi atildi, en fazla 6
	uint32_t Speed_Counter;
	uint8_t Start; // Calismaya basladiktan sonraki FOC sayisi
	uint32_t Led_Tick;
}Count_TypeDef;

typedef struct{
	uint16_t ADC_Value; //ADC 12-bit Value.
	float Rpm_Ref;
} Pot_TypeDef;

typedef struct{
	uint8_t Hall_A; // Hall Efect of A Value.
	uint8_t Hall_B; // Hall Efect of B Value.
	uint8_t Hall_C; // Hall Efect of C Value.
	float Degree; // Elektriksel aci (derece)
} Hall_TypeDef;

typedef struct{
	uint16_t Voltage_ADC;
	float Voltage;
} Voltage_TypeDef;

//ADC kesmesi ve main birlikte kullaniyor
typedef struct{
	volatile Status_TypeDef	Status;
	Hall_TypeDef 	Hall;
	volatile Motor_TypeDef 	Motor;
	Pot_TypeDef 	Pot;
	Voltage_TypeDef Voltage;
	Current_TypeDef	Current;
	Count_TypeDef 	Count;
} MCU_TypeDef;

extern FOC_HandleTypeDef sFOC;
extern PI_HandleTypeDef sPI; // Hiz PI'si
extern MCU_TypeDef sMCU_TypeDef;
/*************************************************************************************************/
/* MCU_ReadControl.c */
void System_Control(void);
void Enable_ReadControl(void);
void Forward_ReadControl(void);
void Current_ReadControl(Current_TypeDef *cr);
void Phase_Current_Values(Current_TypeDef *cr);
void Voltage_ReadControl(Voltage_TypeDef *Voltage);
void Pot_ReadControl(Pot_TypeDef *pot);
float Speed_for_Kmh(float rpm, float wheel_diameter);
void System_Led(Count_TypeDef *count);

/* MCU_Drive.c */
void Hall_Read(Hall_TypeDef *hall);
int Hall_Index(uint8_t hall_code);
void Motor_Rpm_Calculator(Count_TypeDef *count);
void Rotor_Angle(Hall_TypeDef *hall, Count_TypeDef *count);
void Motor_Init(void);
void Main_Code(void);
/**************************************************************************************************/
/* FOC.c */
void Clarke_Transform(Current_TypeDef *cr, FOC_HandleTypeDef *FOC);
void Park_Transform(FOC_HandleTypeDef *FOC, float s, float c);
float PI_Control(PI_HandleTypeDef *pi, float reference, float measure, float ts);
void Inverse_Park_Transform(FOC_HandleTypeDef *FOC, float s, float c);
void SVPWM_Calculate(FOC_HandleTypeDef *FOC, float Vdc);
void FOC_Init(void);
void FOC_Reset(void);
void FOC_Algorithm(void);

void FOC_PWM(float Ta, float Tb, float Tc);
void FOC_PWM_Init(void);
void FOC_PWM_Start(void);
void FOC_PWM_Stop(void);

#endif /* INC_MCU_INC_FOC_H_ */
