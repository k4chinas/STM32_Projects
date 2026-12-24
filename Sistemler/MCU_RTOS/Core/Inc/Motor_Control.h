/*
 * Motor_Control.h
 *
 *  Created on: Jan 29, 2025
 */

#ifndef INC_MOTOR_CONTROL_H_
#define INC_MOTOR_CONTROL_H_

#include "main.h"

#define POLE_PAIRS 28			// Motor 56 kutuplu, 28 kutup cifti
#define WHEEL_DIAMETER 0.56f	// Teker capi (m)
#define CURRENT_MAX 60.0f		// Asiri akim siniri (A), motora gore ayarlanmali
#define CURRENT_LIMIT 30.0f	// Bu akimdan sonra duty artmaz, azaltilir (A)
#define DUTY_RAMP 2				// Duty 1 ms'de en fazla bu kadar artar
#define POT_MIN 50				// Bu ADC degerinin altinda gaz yok sayiliyor
#define STOP_TIME 300			// Bu sure (ms) hall degismezse motor durmus demektir
#define TURN_MIN 2000			// Bundan kisa elektriksel tur (us) olamaz, hall gurultusu sayiliyor

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim8;

typedef struct{
	uint8_t enable; // 0 -> enable on, 1 -> enable off
	uint8_t forward;	// 0 -> forward, 1 -> reverse
	uint8_t pot; 	// 0 -> pot on, 1 -> pot off
	uint8_t current; //0 -> normal, 1 -> asiri akim (enable kapatilana kadar kalir)

	uint8_t system; // 0 -> system on, 1 -> system off
	uint8_t moving; // 1 -> motor running, 0 -> motor stop
} Status_TypeDef;

typedef struct{
	uint32_t Current_Adc[3]; //All Phase Current Reading Buffer for ADC DMA.
	float F_Current_A; // Phase A Current Value.
	float F_Current_B; // Phase B Current Value.
	float F_Current_C; // Phase C Current Value.
	float F_Current_Max; // Uc fazin en buyugu (mutlak deger)
	uint8_t Over_Counter; // Ust uste kac kere sinir asildi
} Current_TypeDef;

typedef struct{
	float F_Rpm; // Motor RPM Value.
	float F_Speed_Kmh; //Vehicle Speed Value Km/h.
	uint8_t Motor_States; // Hall kodu, 1-6 arasi. 0 ve 7 hatali.
	uint8_t Motor_States_Last; // Bir onceki hall kodu.
} Motor_TypeDef;

typedef struct{
	uint32_t Turn_Last; // Son elektriksel turun zamani (us)
	uint32_t Turn_Gap; // Iki tur arasindaki sure (us)
	uint32_t Last_Change; // Hall'in en son degistigi an (ms)
}Count_TypeDef;

typedef struct{
	uint32_t CCR; //Duty CCR value.
	uint32_t Duty_Max; // Maximum System Duty.
	uint32_t Duty_Perc; // Duty Percentage.
	int I_Duty; // Istenen duty
	int Duty_Out; // Motora verilen duty
	uint16_t ADC_Value; //ADC 12-bit Value.
} Duty_TypeDef;

typedef struct{
	uint8_t Hall_A; // Hall Efect of A Value.
	uint8_t Hall_B; // Hall Efect of B Value.
	uint8_t Hall_C; // Hall Efect of C Value.
} Hall_TypeDef;

/* HizTask'tan HaberTask'a kuyrukla giden bilgi */
typedef struct{
	float F_Rpm;
	float F_Speed_Kmh;
	float F_Current_Max;
	int Duty_Out;
	uint8_t enable;
	uint8_t pot;
	uint8_t current;
	uint8_t system;
} Durum_TypeDef;
/**************************************************************************************/
void Motor_Init(void); // PWM, ADC ve sayaclari baslatir.
void Main_Code(Status_TypeDef *status); // Gaz ve yon, 1 ms'de bir.
void Motor_Adim(void); // Hall'i okuyup o anki adimi surer.
void Hiz_Kontrol(Status_TypeDef *status); // Hiz PI'si, PI_PERIOD'da bir.
void Durum_Oku(Durum_TypeDef *durum);

void System_Control(Status_TypeDef *status);
void Enable_ReadControl(Status_TypeDef *status); // Enable Control and Read Functions.
void Forward_ReadControl(Status_TypeDef *status); // Forward/Reverse Control and Read Functions.
void Current_ReadControl(Current_TypeDef *cr); // Akim ADC'sini DMA ile baslatir.
void Pot_ReadControl(Status_TypeDef *status, Duty_TypeDef *duty); // Pot Control and Read Functions.

void Duty_Windup(Duty_TypeDef *pot); // Pot degerini duty'e cevirir ve sinirlar.
void Duty_Ramp(Duty_TypeDef *pot, Current_TypeDef *cr); // Yumusak kalkis ve akim sinirlama.
void Phase_Current_Values(Status_TypeDef *status, Current_TypeDef *cr); // Faz akimlari ve asiri akim korumasi.

void Hall_Read(Hall_TypeDef *hall); // Hall Efect Read for Rotor Position.
void Hall_States(Hall_TypeDef *hall, Motor_TypeDef *motor); // Convert Halls Binary Value.
void Motor_States(int H_A, int H_B, int H_C, uint8_t L_A, uint8_t L_B, uint8_t L_C); // Set MOSFETs PWM for all Phase.

void Motor_Clockwise(Motor_TypeDef *motor); // Motor moves Clockwise way.
void Motor_CClockwise(Motor_TypeDef *motor); // Motor moves Counter Clockwise way.

void Motor_Turn_Counter(Motor_TypeDef *motor, Count_TypeDef *count); // Elektriksel tur suresini olcer.
void Motor_Rpm_Calculator(Motor_TypeDef *motor, Count_TypeDef *count); // Calculations for Motor RPM.
float Speed_for_Kmh(float rpm, float wheel_diameter); //RPM to Km/h Calculator.

void System_Led(Durum_TypeDef *durum);
#endif /* INC_MOTOR_CONTROL_H_ */
