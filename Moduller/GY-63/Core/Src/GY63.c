/*
 * GY63.c
 *
 *  Created on: Dec 30, 2025
 */

#include "GY63.h"

/* CS kontrolu ile komut gonderip istenirse cevap okur */
static GY63_Status GY63_Transfer(GY63 *GY, uint8_t Command, uint8_t *RxBuffer, uint16_t Size){
	HAL_StatusTypeDef st;

	HAL_GPIO_WritePin(GY->CS_Port, GY->CS, GPIO_PIN_RESET);
	st = HAL_SPI_Transmit(GY->hspi, &Command, 1, 10);
	if(st == HAL_OK && Size > 0) st = HAL_SPI_Receive(GY->hspi, RxBuffer, Size, 20);
	HAL_GPIO_WritePin(GY->CS_Port, GY->CS, GPIO_PIN_SET);

	return (st == HAL_OK) ? GY63_OK : GY63_ERR_SPI;
}

GY63_Status GY63_SPI_Reset(GY63 *GY,SPI_HandleTypeDef *hspi){
	GY->hspi = hspi;
	GY63_Status st = GY63_Transfer(GY, GY63_RESET, NULL, 0);
	HAL_Delay(5);	// PROM'un yuklenmesi 2.8 ms suruyor
	return st;
}

static uint16_t GY63_PROM_Data(GY63 *GY, uint8_t Command, GY63_Status *st){
	uint8_t RxBuffer[2] = {0};

	if(GY63_Transfer(GY, Command, RxBuffer, 2) != GY63_OK) *st = GY63_ERR_SPI;
	return (RxBuffer[0] << 8) | RxBuffer[1];
}

/* Datasheet'teki (AN520) 4 bitlik PROM CRC hesabi */
static uint8_t GY63_CRC4(PROM_Data *PROM){
	uint16_t prom[8] = {PROM->Factory_Data, PROM->Pressure_Sens, PROM->P_Offset, PROM->TCS,
	                    PROM->TCO, PROM->T_REF, PROM->TEMPSENS, PROM->CRC_V};
	uint16_t rem = 0;

	prom[7] &= 0xFF00;	// CRC'nin kendisi hesaba katilmiyor
	for(int cnt = 0; cnt < 16; cnt++){
		if(cnt % 2) rem ^= prom[cnt / 2] & 0x00FF;
		else        rem ^= prom[cnt / 2] >> 8;

		for(int bit = 0; bit < 8; bit++){
			if(rem & 0x8000) rem = (rem << 1) ^ 0x3000;
			else             rem = rem << 1;
		}
	}
	return (rem >> 12) & 0x0F;
}

GY63_Status GY63_PROM_Read(GY63 *GY){
	GY63_Status st = GY63_OK;

	GY->PROM.Factory_Data 	= GY63_PROM_Data(GY, Factory_Data, &st);
	GY->PROM.Pressure_Sens 	= GY63_PROM_Data(GY, Pressure_Sens, &st);
	GY->PROM.P_Offset 		= GY63_PROM_Data(GY, P_Offset, &st);
	GY->PROM.TCS 			= GY63_PROM_Data(GY, TCS, &st);
	GY->PROM.TCO 			= GY63_PROM_Data(GY, TCO, &st);
	GY->PROM.T_REF 			= GY63_PROM_Data(GY, T_REF, &st);
	GY->PROM.TEMPSENS 		= GY63_PROM_Data(GY, TEMPSENS, &st);
	GY->PROM.CRC_V 			= GY63_PROM_Data(GY, CRC_V, &st);

	if(st != GY63_OK) return st;
	// Sensor bagli degilse hepsi 0 okunuyor, CRC de 0 cikiyor
	if(GY->PROM.Pressure_Sens == 0 || GY63_CRC4(&GY->PROM) != (GY->PROM.CRC_V & 0x000F)) return GY63_ERR_CRC;
	return GY63_OK;
}

GY63_Status GY63_Init(GY63 *GY, SPI_HandleTypeDef *hspi, GPIO_TypeDef* CS_PORT, uint16_t CS_PIN){
	GY->hspi = hspi;
	GY->CS_Port = CS_PORT;
	GY->CS = CS_PIN;

	HAL_GPIO_WritePin(GY->CS_Port, GY->CS, GPIO_PIN_SET);
	HAL_Delay(10);

	if(GY63_SPI_Reset(GY, hspi) != GY63_OK) return GY63_ERR_SPI;
	return GY63_PROM_Read(GY);
}

/* Cevrimi baslatir, bekler ve 24 bit ADC sonucunu okur */
static GY63_Status GY63_Read_ADC(GY63 *GY, uint8_t Command, uint32_t *Data){
	uint8_t RxBuffer[3] = {0};

	if(GY63_Transfer(GY, Command, NULL, 0) != GY63_OK) return GY63_ERR_SPI;
	HAL_Delay(10);	// OSR 4096'da cevrim en fazla 9.04 ms
	if(GY63_Transfer(GY, GY63_ADC_READ, RxBuffer, 3) != GY63_OK) return GY63_ERR_SPI;

	*Data = ((uint32_t)RxBuffer[0] << 16) | (RxBuffer[1] << 8) | RxBuffer[2];
	return GY63_OK;
}

static void GY63_Calculate(GY63 *GY){
	int64_t T2 = 0, OFF2 = 0, SENS2 = 0;

	GY->dT = (int32_t)GY->Digital_Temprature - ((int32_t)GY->PROM.T_REF << 8);
	GY->TEMP  = 2000 + (((int64_t)GY->dT * GY->PROM.TEMPSENS) >> 23);

#if GY63_CHIP_MS5607
	GY->OFF = ((int64_t)GY->PROM.P_Offset << 17) + (((int64_t)GY->PROM.TCO * GY->dT) >> 6);
	GY->SENS = ((int64_t)GY->PROM.Pressure_Sens << 16) + (((int64_t)GY->PROM.TCS * GY->dT) >> 7);
#else
	GY->OFF = ((int64_t)GY->PROM.P_Offset << 16) + (((int64_t)GY->PROM.TCO * GY->dT) >> 7);
	GY->SENS = ((int64_t)GY->PROM.Pressure_Sens << 15) + (((int64_t)GY->PROM.TCS * GY->dT) >> 8);
#endif

	/* 20 C altinda ikinci derece sicaklik duzeltmesi */
	if(GY->TEMP < 2000){
		int64_t low = (int64_t)(GY->TEMP - 2000) * (GY->TEMP - 2000);
		int64_t vlow = (int64_t)(GY->TEMP + 1500) * (GY->TEMP + 1500);

		T2 = ((int64_t)GY->dT * GY->dT) >> 31;
#if GY63_CHIP_MS5607
		OFF2 = (61 * low) >> 4;
		SENS2 = 2 * low;
		if(GY->TEMP < -1500){
			OFF2 += 15 * vlow;
			SENS2 += 8 * vlow;
		}
#else
		OFF2 = (5 * low) >> 1;
		SENS2 = (5 * low) >> 2;
		if(GY->TEMP < -1500){
			OFF2 += 7 * vlow;
			SENS2 += (11 * vlow) >> 1;
		}
#endif
	}
	GY->TEMP -= (int32_t)T2;
	GY->OFF -= OFF2;
	GY->SENS -= SENS2;

	GY->Pressure = (int32_t)(((((int64_t)GY->Digital_Pressure * GY->SENS) >> 21) - GY->OFF) >> 15);

	GY->Temperature_C = (float)GY->TEMP / 100.0f;

	float sea_level_pa = 101325.0f;	// yerel deniz seviyesi basinci girilirse yukseklik daha dogru olur
	GY->Altitude = 44330.0f * (1.0f - powf((float)GY->Pressure / sea_level_pa, 0.1903f));
}

GY63_Status GY63_Get_Data(GY63 *GY, uint8_t Temprature_OSR, uint8_t Pressure_OSR){
	if(GY63_Read_ADC(GY, Temprature_OSR, &GY->Digital_Temprature) != GY63_OK) return GY63_ERR_SPI;
	if(GY63_Read_ADC(GY, Pressure_OSR, &GY->Digital_Pressure) != GY63_OK) return GY63_ERR_SPI;

	GY63_Calculate(GY);
	return GY63_OK;
}
