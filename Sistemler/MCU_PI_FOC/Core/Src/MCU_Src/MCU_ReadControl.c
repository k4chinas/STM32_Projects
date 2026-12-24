/*
 * MCU_ReadControl.c
 *
 *  Created on: Jul 19, 2025
 */

#include <MCU_Inc/ACS.h>
#include <MCU_Inc/FOC.h>
#include "math.h"

/*
 * Enable acik, gaz var, gerilim normal ve asiri akim yoksa motor suruluyor.
 */
void System_Control(void){
	volatile Status_TypeDef *status = &sMCU_TypeDef.Status;
	uint8_t calis;

	if(status->enable == 0){
		status->current = 0; //Asiri akim hatasi enable kapatilinca siliniyor
	}
	calis = (status->enable == 1) && (status->pot == 1) && (status->current == 0)
			&& (sMCU_TypeDef.Voltage.Voltage > VDC_MIN);

	if((calis == 1) && (status->system == 0)){
		__disable_irq();
		if(status->current == 0){ //Tam bu arada asiri akim gelmis olabilir
			FOC_Reset();
			sMCU_TypeDef.Count.Start = 0;
			status->system = 1; //Cikislar ilk FOC hesabindan sonra ADC kesmesinde aciliyor
		}
		__enable_irq();
	}
	else if((calis == 0) && (status->system == 1)){
		status->system = 0;
		FOC_PWM_Stop();
	}
}

void Enable_ReadControl(void){
	//If Enable Get 0 Switch Enable; If Enable Get 1 Switch Disable.
	sMCU_TypeDef.Status.enable = (HAL_GPIO_ReadPin(Enable_GPIO_Port, Enable_Pin) == GPIO_PIN_RESET) ? 1 : 0;
}

void Forward_ReadControl(void){
	//If Forward Get 0 Switch Forward; If Forward Get 1 Switch Reverse.
	sMCU_TypeDef.Status.forward = (HAL_GPIO_ReadPin(FWD_REV_GPIO_Port, FWD_REV_Pin) == GPIO_PIN_RESET) ? 1 : 0;
}

void Current_ReadControl(Current_TypeDef *cr){
	HAL_ADC_Start_DMA(&hadc2, cr->Current_Adc, 3);
}

void Phase_Current_Values(Current_TypeDef *cr){
	cr->F_Current_A = ACS758LCB_100B(3.3f, cr->Current_Adc[0]);
	cr->F_Current_B = ACS758LCB_100B(3.3f, cr->Current_Adc[1]);
	cr->F_Current_C = ACS758LCB_100B(3.3f, cr->Current_Adc[2]);

	if((fabsf(cr->F_Current_A) > CURRENT_MAX) || (fabsf(cr->F_Current_B) > CURRENT_MAX) || (fabsf(cr->F_Current_C) > CURRENT_MAX)){
		cr->Over_Counter++;
	}else{
		cr->Over_Counter = 0;
	}
	//3 olcum ust uste asarsa (0.3 ms) hemen kapat
	if(cr->Over_Counter >= 3){
		cr->Over_Counter = 0;
		FOC_PWM_Stop();
		sMCU_TypeDef.Status.system = 0;
		sMCU_TypeDef.Status.current = 1;
	}
}

void Voltage_ReadControl(Voltage_TypeDef *Voltage){
	HAL_ADC_Start(&hadc3);
	if(HAL_ADC_PollForConversion(&hadc3, 2) == HAL_OK){
		Voltage->Voltage_ADC = HAL_ADC_GetValue(&hadc3);
	}else{
		Voltage->Voltage_ADC = 0;
	}
	Voltage->Voltage = (VDC_MAX * Voltage->Voltage_ADC) / 4095.0f;
}

void Pot_ReadControl(Pot_TypeDef *pot){
	HAL_ADC_Start(&hadc1);
	if(HAL_ADC_PollForConversion(&hadc1, 2) == HAL_OK){
		pot->ADC_Value = HAL_ADC_GetValue(&hadc1);
	}else{
		pot->ADC_Value = 0; //Okunamazsa gazi kes
	}

	//Sinirda acilip kapanmasin diye iki ayri esik var
	if(pot->ADC_Value > POT_ON){
		sMCU_TypeDef.Status.pot = 1;
	}else if(pot->ADC_Value < POT_OFF){
		sMCU_TypeDef.Status.pot = 0;
	}
	pot->Rpm_Ref = (pot->ADC_Value * RPM_MAX) / 4095.0f;
}

float Speed_for_Kmh(float rpm, float wheel_diameter){
	float cevre = wheel_diameter * PI_F;
	return ((cevre * rpm) * 60.0f) / 1000.0f;
}

/*
 * PB15: asiri akim, PB12: yarim saniyede bir yanip soner (program calisiyor)
 */
void System_Led(Count_TypeDef *count){
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, sMCU_TypeDef.Status.current ? GPIO_PIN_SET : GPIO_PIN_RESET);

	if((HAL_GetTick() - count->Led_Tick) >= 500){
		count->Led_Tick = HAL_GetTick();
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_12);
	}
}
