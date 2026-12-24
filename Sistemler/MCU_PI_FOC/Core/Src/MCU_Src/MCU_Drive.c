/*
 * MCU_Drive.c
 *
 *  Created on: Jul 19, 2025
 */

#include <MCU_Inc/FOC.h>


void Hall_Read(Hall_TypeDef *hall){
	hall->Hall_A = HAL_GPIO_ReadPin(Hall_A_GPIO_Port, Hall_A_Pin);
	hall->Hall_B = HAL_GPIO_ReadPin(Hall_B_GPIO_Port, Hall_B_Pin);
	hall->Hall_C = HAL_GPIO_ReadPin(Hall_C_GPIO_Port, Hall_C_Pin);
	sMCU_TypeDef.Motor.Motor_States = (hall->Hall_A << 2) | (hall->Hall_B << 1) | (hall->Hall_C);
}

/*
 * 120 derece hall ileri yonde 5-4-6-2-3-1 sirasiyla geliyor.
 * Donus: siradaki yeri (0-5), hatali kodda -1
 */
int Hall_Index(uint8_t hall_code){
	switch(hall_code){
	case 0b101: return 0;
	case 0b100: return 1;
	case 0b110: return 2;
	case 0b010: return 3;
	case 0b011: return 4;
	case 0b001: return 5;
	default: return -1;
	}
}

/*
 * Yon ve hiz. Hiz son 6 hall adiminin (bir elektriksel tur) suresinden, her adimda yeniden
 * hesaplaniyor. Turda bir kere hesaplayinca dusuk hizda olcum gec kaliyor, hiz saliniyordu.
 */
void Motor_Rpm_Calculator(Count_TypeDef *count){
	volatile Motor_TypeDef *motor = &sMCU_TypeDef.Motor;
	uint32_t simdi = TIM5->CNT; //1 us

	if(motor->Motor_States != motor->Motor_States_Last){
		int yeni = Hall_Index(motor->Motor_States);
		int eski = Hall_Index(motor->Motor_States_Last);

		if((yeni >= 0) && (eski >= 0)){
			int8_t yon = (((yeni - eski + 6) % 6) <= 3) ? 1 : -1;

			if(yon != motor->Dir){
				motor->Dir = yon;
				motor->F_Rpm = 0;
				count->Step = 0;
			}
			if(count->Step == 6){
				count->Turn_Gap = simdi - count->Step_Time[count->Step_Index]; //En eski adim
				if(count->Turn_Gap > 0){
					motor->F_Rpm = motor->Dir * (60000000.0f / ((float)count->Turn_Gap * POLE_PAIRS));
				}
			}else{
				count->Step++;
			}
			count->Step_Time[count->Step_Index] = simdi;
			count->Step_Index = (count->Step_Index + 1) % 6;
		}
		count->Change_Time = simdi;
		count->Change_Tick = HAL_GetTick();
		sMCU_TypeDef.Status.rpm_flag = 1;
		motor->Motor_States_Last = motor->Motor_States;
	}
	else if((HAL_GetTick() - count->Change_Tick) > STOP_TIME){
		sMCU_TypeDef.Status.rpm_flag = 0;
		motor->F_Rpm = 0;
		count->Step = 0;
	}
}

/*
 * Hall 60 derecelik bolgeyi veriyor, bolge icindeki yeri hizdan tahmin ediyoruz.
 */
void Rotor_Angle(Hall_TypeDef *hall, Count_TypeDef *count){
	int bolge = Hall_Index(sMCU_TypeDef.Motor.Motor_States);
	float rpm = sMCU_TypeDef.Motor.F_Rpm;
	float derece;

	if(bolge < 0) return; //Hatali kodda son aciyi koru

	derece = (bolge * 60.0f) + HALL_OFFSET; //Bolgenin ortasi
	if(rpm != 0){
		//rpm * 6 = mekanik derece/s
		float ilerleme = rpm * 6.0f * POLE_PAIRS * ((TIM5->CNT - count->Change_Time) / 1000000.0f);
		if(ilerleme > 60.0f) ilerleme = 60.0f;
		if(ilerleme < -60.0f) ilerleme = -60.0f;
		derece += ilerleme - (sMCU_TypeDef.Motor.Dir * 30.0f);
	}
	if(derece >= 360.0f) derece -= 360.0f;
	hall->Degree = derece;
}

void Motor_Init(void){
	HAL_TIM_Base_Start(&htim5);

	Hall_Read(&sMCU_TypeDef.Hall);
	sMCU_TypeDef.Motor.Motor_States_Last = sMCU_TypeDef.Motor.Motor_States;
	sMCU_TypeDef.Motor.Dir = 1;
	Forward_ReadControl();
	Voltage_ReadControl(&sMCU_TypeDef.Voltage);

	FOC_Init();
	Current_ReadControl(&sMCU_TypeDef.Current); //ADC2, TIM8 tetigini bekliyor
	FOC_PWM_Init(); //Sayaclar calismaya baslayinca ADC kesmesi de gelmeye baslar
}

/*
 * Yavas isler main dongusunde, FOC ise asagidaki ADC kesmesinde
 */
void Main_Code(void){
	Voltage_ReadControl(&sMCU_TypeDef.Voltage);
	Pot_ReadControl(&sMCU_TypeDef.Pot);
	Enable_ReadControl();

	//Yon sadece motor dururken ve gaz yokken degisir
	if((sMCU_TypeDef.Status.rpm_flag == 0) && (sMCU_TypeDef.Status.pot == 0)){
		Forward_ReadControl();
	}
	System_Control();

	sMCU_TypeDef.Motor.F_Speed = Speed_for_Kmh(sMCU_TypeDef.Motor.F_Rpm, WHEEL_DIAMETER);
	System_Led(&sMCU_TypeDef.Count);
}

/*
 * ADC2'yi TIM8 tetikliyor (10 kHz), uc akim da DMA ile gelince burasi calisiyor.
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){
	if(hadc->Instance != ADC2) return;

	Phase_Current_Values(&sMCU_TypeDef.Current);
	Hall_Read(&sMCU_TypeDef.Hall);
	Motor_Rpm_Calculator(&sMCU_TypeDef.Count);
	Rotor_Angle(&sMCU_TypeDef.Hall, &sMCU_TypeDef.Count);

	if(sMCU_TypeDef.Status.system == 1){
		FOC_Algorithm();
		//Yeni CCR degerleri bir sonraki PWM guncellemesinde yukleniyor, cikislari ondan sonra ac
		if(sMCU_TypeDef.Count.Start < 2){
			sMCU_TypeDef.Count.Start++;
			if(sMCU_TypeDef.Count.Start == 2) FOC_PWM_Start();
		}
	}
}
