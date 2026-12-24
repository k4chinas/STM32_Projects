/*
 * Motor_Control.c
 *
 *  Created on: Jan 29, 2025
 */

#include "main.h"
#include "cmsis_os.h"
#include "math.h"
#include <Motor_Control.h>
#include <ACS.h>
#include <Speed_PI.h>

extern Status_TypeDef sStatus_TypeDef;
extern Motor_TypeDef sMotor_TypeDef;
extern Current_TypeDef sCurrent_TypeDef;
extern Count_TypeDef sCount_TypeDef;
extern Duty_TypeDef sDuty_TypeDef;
extern Hall_TypeDef sHall_TypeDef;

/*
 * Baslangicta butun anahtarlar kapali, PWM kanallari bir kere burada aciliyor.
 */
void Motor_Init(void){
	HAL_TIM_Base_Start(&htim5);

	Motor_States(0, 0, 0, 0, 0, 0);
	HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_3);
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);

	sDuty_TypeDef.Duty_Max = (sDuty_TypeDef.CCR * sDuty_TypeDef.Duty_Perc) / 100;

	Enable_ReadControl(&sStatus_TypeDef);
	Forward_ReadControl(&sStatus_TypeDef);
	Pot_ReadControl(&sStatus_TypeDef, &sDuty_TypeDef);

	Hall_Read(&sHall_TypeDef);
	Hall_States(&sHall_TypeDef, &sMotor_TypeDef);
	sMotor_TypeDef.Motor_States_Last = sMotor_TypeDef.Motor_States;

	Current_ReadControl(&sCurrent_TypeDef); //Bundan sonra akim kesmesi de calisiyor
}

/*
 * MotorTask 1 ms'de bir cagiriyor. Burada sadece duty ve yon belli oluyor, surme Motor_Adim'da.
 */
void Main_Code(Status_TypeDef *status){
	Pot_ReadControl(&sStatus_TypeDef, &sDuty_TypeDef);
#if HIZ_KONTROL
	if(status->pot == 1){
		sDuty_TypeDef.I_Duty = 0; //Gaz birakilinca HizTask'i beklemeden kes
	}
#else
	Duty_Windup(&sDuty_TypeDef);
#endif

	Duty_Ramp(&sDuty_TypeDef, &sCurrent_TypeDef);

	//Yon sadece motor dururken ve gaz yokken degisebilir
	if((status->moving == 0) && (status->pot == 1)){
		Forward_ReadControl(&sStatus_TypeDef);
	}
}

/*
 * Hem hall kesmesinden hem MotorTask'tan (kritik bolgede) cagriliyor.
 */
void Motor_Adim(void){
	Hall_Read(&sHall_TypeDef);
	Hall_States(&sHall_TypeDef, &sMotor_TypeDef);
	Motor_Turn_Counter(&sMotor_TypeDef, &sCount_TypeDef);

	if(sStatus_TypeDef.system == 1){
		Motor_States(0, 0, 0, 0, 0, 0);
	}
	else if(sStatus_TypeDef.forward == 0){
		Motor_CClockwise(&sMotor_TypeDef);
	}
	else{
		Motor_Clockwise(&sMotor_TypeDef);
	}
}

/*
 * HizTask PI_PERIOD'da bir cagiriyor. Pot hiz referansi veriyor, duty PI'dan cikiyor.
 */
void Hiz_Kontrol(Status_TypeDef *status){
	if((status->system == 0) && (status->pot == 0)){
		sPI_HandleTypeDef.Rpm_Ref = (sDuty_TypeDef.ADC_Value * RPM_MAX) / 4095.0f;
		PI_Algorithm(&sPI_HandleTypeDef);
	}else{
		PI_Reset(&sPI_HandleTypeDef);
		sDuty_TypeDef.I_Duty = 0;
	}
}

/*
 * Kritik bolgede cagrilmali, arada akim kesmesi hata bayragini degistirebilir.
 */
void System_Control(Status_TypeDef *status){
	Enable_ReadControl(status);
	if(status->enable == 1){
		status->current = 0; //Asiri akim hatasi enable kapatilinca siliniyor
	}

	status->system = status->enable | status->current;
	if(status->system == 1){
		sDuty_TypeDef.I_Duty = 0;
		sDuty_TypeDef.Duty_Out = 0;
	}
}

/*
 * Enable Control and Read Functions.
 */
void Enable_ReadControl(Status_TypeDef *status){
	//If Enable Get 0 Switch Enable; If Enable Get 1 Switch Disable.
	status->enable = HAL_GPIO_ReadPin(ENABLE_GPIO_Port, ENABLE_Pin);
}

/*
 * Forward/Reverse Control and Read Functions.
 */
void Forward_ReadControl(Status_TypeDef *status){
	//If Forward Get 0 Switch Forward; If Forward Get 1 Switch Reverse.
	status->forward = HAL_GPIO_ReadPin(FWR_REV_GPIO_Port,FWR_REV_Pin);
}

/*
 * 	 ADC1 uc kanali surekli ceviriyor, DMA sonuclari Current_Adc'ye yaziyor.
 */
void Current_ReadControl(Current_TypeDef *cr){
	//Ilk cevrim bitene kadar 0 A gorunsun (cift yonlu sensorde orta nokta)
	cr->Current_Adc[0] = 2048;
	cr->Current_Adc[1] = 2048;
	cr->Current_Adc[2] = 2048;
	HAL_ADC_Start_DMA(&hadc1, cr->Current_Adc, 3);
	__HAL_DMA_DISABLE_IT(hadc1.DMA_Handle, DMA_IT_HT); //Yarim transfer kesmesi gerekmiyor
}

/*
 * Read Per Phase ADC Bit and run ACS.
 */
void Phase_Current_Values(Status_TypeDef *status, Current_TypeDef *cr){
	cr->F_Current_A = ACS758LCB_100B(3.3f, cr->Current_Adc[0]);
	cr->F_Current_B = ACS758LCB_100B(3.3f, cr->Current_Adc[1]);
	cr->F_Current_C = ACS758LCB_100B(3.3f, cr->Current_Adc[2]);

	cr->F_Current_Max = fmaxf(fabsf(cr->F_Current_A), fmaxf(fabsf(cr->F_Current_B), fabsf(cr->F_Current_C)));

	if(cr->F_Current_Max > CURRENT_MAX){
		if(cr->Over_Counter < 5){
			cr->Over_Counter++;
		}
	}else{
		cr->Over_Counter = 0;
	}
	//Tek bir gurultulu olcumde kapanmasin diye 5 kere bekliyoruz
	if((cr->Over_Counter >= 5) && (status->current == 0)){
		status->current = 1;
		status->system = 1;
		Motor_States(0, 0, 0, 0, 0, 0);
	}
}

/*
 * Pot Control and Read Functions.
 */
void Pot_ReadControl(Status_TypeDef *status, Duty_TypeDef *duty){
	HAL_ADC_Start(&hadc2);
	if(HAL_ADC_PollForConversion(&hadc2, 2) == HAL_OK){
		duty->ADC_Value = HAL_ADC_GetValue(&hadc2);
	}else{
		duty->ADC_Value = 0; //Okunamazsa gazi kes
	}

	if(duty->ADC_Value < POT_MIN){
		status->pot = 1;
	} else {
		status->pot = 0;
	}
}

/*
 *  Pot degerinden duty hesabi, Duty_Max'i gecemez.
 */
void Duty_Windup(Duty_TypeDef *pot){
	if(pot->ADC_Value < POT_MIN){
		pot->I_Duty = 0;
		return;
	}
	pot->I_Duty = (pot->CCR * pot->ADC_Value) / 4095;
	if(pot->I_Duty > (int)pot->Duty_Max){
		pot->I_Duty = pot->Duty_Max;
	}
}

/*
 * Kalkista motor kisa devre gibi akim cektigi icin duty yavas artiyor.
 * Akim sinirin ustundeyse geri iniyor, azaltma istegi hemen uygulaniyor.
 */
void Duty_Ramp(Duty_TypeDef *pot, Current_TypeDef *cr){
	if(pot->I_Duty <= pot->Duty_Out){
		pot->Duty_Out = pot->I_Duty;
	}
	if(cr->F_Current_Max > CURRENT_LIMIT){
		pot->Duty_Out -= 5 * DUTY_RAMP;
		if(pot->Duty_Out < 0) pot->Duty_Out = 0;
	}
	else if(pot->Duty_Out < pot->I_Duty){
		pot->Duty_Out += DUTY_RAMP;
	}
}

/*
 * Hall Efect Read for Rotor Position.
 */
void Hall_Read(Hall_TypeDef *hall){
	hall->Hall_A = HAL_GPIO_ReadPin(HALL_A_GPIO_Port, HALL_A_Pin);
	hall->Hall_B = HAL_GPIO_ReadPin(HALL_B_GPIO_Port, HALL_B_Pin);
	hall->Hall_C = HAL_GPIO_ReadPin(HALL_C_GPIO_Port, HALL_C_Pin);
}

/*
 * Convert Halls Binary Value.
 */
void Hall_States(Hall_TypeDef *hall, Motor_TypeDef *motor){
	motor->Motor_States = (hall->Hall_A << 2) | (hall->Hall_B << 1) | (hall->Hall_C);
}

/*
 *  Set MOSFETs PWM for all Phase. Ust anahtarlar PWM, alt anahtarlar surekli acik.
 */
void Motor_States(int H_A, int H_B, int H_C, uint8_t L_A, uint8_t L_B, uint8_t L_C){
	static uint8_t Last = 0;
	uint8_t Now = ((H_A > 0) << 5) | ((H_B > 0) << 4) | ((H_C > 0) << 3) | (L_A << 2) | (L_B << 1) | L_C;

	//Adim degisirken once hepsi kapaniyor, ayni fazin ust ve alti birlikte acik kalmasin
	if(Now != Last){
		HAL_GPIO_WritePin(LOW_A_GPIO_Port, LOW_A_Pin, 0);
		HAL_GPIO_WritePin(LOW_B_GPIO_Port, LOW_B_Pin, 0);
		HAL_GPIO_WritePin(LOW_C_GPIO_Port, LOW_C_Pin, 0);
		TIM8->CCR1 = 0;
		TIM8->CCR3 = 0;
		TIM1->CCR2 = 0;
		//CCR preload'li, PWM periyodunu beklemeden hemen yuklensin
		TIM8->EGR = TIM_EGR_UG;
		TIM1->EGR = TIM_EGR_UG;

		uint32_t t = TIM5->CNT;
		while((TIM5->CNT - t) < 2); //2 us olu zaman
		Last = Now;
	}

	HAL_GPIO_WritePin(LOW_A_GPIO_Port, LOW_A_Pin, L_A);
	HAL_GPIO_WritePin(LOW_B_GPIO_Port, LOW_B_Pin, L_B);
	HAL_GPIO_WritePin(LOW_C_GPIO_Port, LOW_C_Pin, L_C);
	TIM8->CCR1 = H_A;
	TIM8->CCR3 = H_B;
	TIM1->CCR2 = H_C;
}

/*
 * Motor moves Clockwise way.
 *
 * 120 derece hall dizilimi donerken 5-4-6-2-3-1 sirasiyla geliyor (her adimda tek bit degisir).
 * Hall veya faz kablolari farkli bagliysa bu tablo motora gore degistirilmeli.
 */
void Motor_Clockwise(Motor_TypeDef *motor){
	uint8_t motor_states = motor->Motor_States;
	int duty = sDuty_TypeDef.Duty_Out;

	if(duty <= 0){
		Motor_States(0, 0, 0, 0, 0, 0); //Gaz yoksa bosta donsun
	}
	else if(motor_states == 0b00000101){
		Motor_States(duty, 0, 0, 0, 1, 0); //HIGH A - LOW B
	}
	else if(motor_states == 0b00000100){
		Motor_States(duty, 0, 0, 0, 0, 1); //HIGH A - LOW C
	}
	else if(motor_states == 0b00000110){
		Motor_States(0, duty, 0, 0, 0, 1); //HIGH B - LOW C
	}
	else if(motor_states == 0b00000010){
		Motor_States(0, duty, 0, 1, 0, 0); //HIGH B - LOW A
	}
	else if(motor_states == 0b00000011){
		Motor_States(0, 0, duty, 1, 0, 0); //HIGH C - LOW A
	}
	else if(motor_states == 0b00000001){
		Motor_States(0, 0, duty, 0, 1, 0); //HIGH C - LOW B
	}
	else{
		Motor_States(0, 0, 0, 0, 0, 0); //000 ve 111 hatali hall
	}
}

/*
 * 	 Motor moves Counter Clockwise way. Ayni tablonun tersi.
 */
void Motor_CClockwise(Motor_TypeDef *motor){
	uint8_t motor_states = motor->Motor_States;
	int duty = sDuty_TypeDef.Duty_Out;

	if(duty <= 0){
		Motor_States(0, 0, 0, 0, 0, 0);
	}
	else if(motor_states == 0b00000101){
		Motor_States(0, duty, 0, 1, 0, 0); //HIGH B - LOW A
	}
	else if(motor_states == 0b00000100){
		Motor_States(0, 0, duty, 1, 0, 0); //HIGH C - LOW A
	}
	else if(motor_states == 0b00000110){
		Motor_States(0, 0, duty, 0, 1, 0); //HIGH C - LOW B
	}
	else if(motor_states == 0b00000010){
		Motor_States(duty, 0, 0, 0, 1, 0); //HIGH A - LOW B
	}
	else if(motor_states == 0b00000011){
		Motor_States(duty, 0, 0, 0, 0, 1); //HIGH A - LOW C
	}
	else if(motor_states == 0b00000001){
		Motor_States(0, duty, 0, 0, 0, 1); //HIGH B - LOW C
	}
	else{
		Motor_States(0, 0, 0, 0, 0, 0);
	}
}

/*
 *  TIM5 1 us'de bir artiyor. Hall kodu 6'dan her elektriksel turda bir kere cikiyor.
 */
void Motor_Turn_Counter(Motor_TypeDef *motor, Count_TypeDef *count){
	uint32_t now;

	if(motor->Motor_States == motor->Motor_States_Last){
		return;
	}
	count->Last_Change = HAL_GetTick();
	sStatus_TypeDef.moving = 1;

	if(motor->Motor_States_Last == 6){
		now = TIM5->CNT;
		//Kenarda titreyen hall ayni turu iki kere saydirmasin
		if((now - count->Turn_Last) > TURN_MIN){
			count->Turn_Gap = now - count->Turn_Last;
			count->Turn_Last = now;
		}
	}
	motor->Motor_States_Last = motor->Motor_States;
}

/*
 * 	Calculations for Motor RPM. 28 elektriksel tur = 1 mekanik tur.
 */
void Motor_Rpm_Calculator(Motor_TypeDef *motor, Count_TypeDef *count){
	uint32_t gap;

	taskENTER_CRITICAL();
	if((HAL_GetTick() - count->Last_Change) > STOP_TIME){
		sStatus_TypeDef.moving = 0;
		count->Turn_Gap = 0;
	}
	gap = count->Turn_Gap;
	taskEXIT_CRITICAL();

	if(gap > 0){
		motor->F_Rpm = 60000000.0f / ((float)gap * POLE_PAIRS);
	}else{
		motor->F_Rpm = 0;
	}
	motor->F_Speed_Kmh = Speed_for_Kmh(motor->F_Rpm, WHEEL_DIAMETER);
}

/*
 * RPM to Km/h Calculator.
 */
float Speed_for_Kmh(float rpm, float wheel_diameter){
	float cevre = wheel_diameter * 3.1415926f;
	return ((cevre * rpm) * 60.0f) / 1000.0f;
}

void Durum_Oku(Durum_TypeDef *durum){
	durum->F_Rpm = sMotor_TypeDef.F_Rpm;
	durum->F_Speed_Kmh = sMotor_TypeDef.F_Speed_Kmh;
	durum->F_Current_Max = sCurrent_TypeDef.F_Current_Max;
	durum->Duty_Out = sDuty_TypeDef.Duty_Out;
	durum->enable = sStatus_TypeDef.enable;
	durum->pot = sStatus_TypeDef.pot;
	durum->current = sStatus_TypeDef.current;
	durum->system = sStatus_TypeDef.system;
}

void System_Led(Durum_TypeDef *durum){
	HAL_GPIO_WritePin(USERLED_GPIO_Port, USERLED_Pin, (durum->system == 1) ? 1 : 0);
	HAL_GPIO_WritePin(USERLED2_GPIO_Port, USERLED2_Pin, (durum->pot == 0) ? 1 : 0);
}
