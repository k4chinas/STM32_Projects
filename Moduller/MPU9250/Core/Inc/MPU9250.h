/*
 * MPU9250.h
 *
 *  Created on: Sep 7, 2026
 */

#ifndef INC_MODULEDRIVERS_MPU9250_H_
#define INC_MODULEDRIVERS_MPU9250_H_

#include <MPU9250_Address.h>
#include <HAL_Libs.h>

/* Hat secimi: asagidaki satir acilirsa SPI, kapali kalirsa I2C kullanilir.
 * SPI icin CubeMX'te SPI1 de acilmali. Init disindaki fonksiyonlar ayni. */
//#define MPU9250_USE_SPI

#ifdef MPU9250_USE_SPI
  #ifndef HAL_SPI_MODULE_ENABLED
    #error "MPU9250_USE_SPI is defined but the HAL SPI module is disabled. Enable the SPI peripheral in CubeMX (stm32f4xx_hal_conf.h -> HAL_SPI_MODULE_ENABLED)."
  #endif
#else
  #ifndef HAL_I2C_MODULE_ENABLED
    #error "The HAL I2C module is disabled. Enable the I2C peripheral in CubeMX or define MPU9250_USE_SPI."
  #endif
#endif

/* AD0 pini VCC'ye bagliysa MPU9250_ADDR_AD0_HIGH yap */
#ifndef MPU9250_I2C_ADDR
#define MPU9250_I2C_ADDR            MPU9250_ADDR_AD0_LOW
#endif

/* Bus timeouts (ms) */
#define MPU9250_I2C_TO              50U
#define MPU9250_SPI_TO              50U

/* SPI: register adresinin en ust biti 1 = okuma, 0 = yazma */
#define MPU9250_SPI_READ_BIT        0x80

typedef enum{
    ACCEL_SCALE_2G  = 0,
    ACCEL_SCALE_4G  = 1,
    ACCEL_SCALE_8G  = 2,
    ACCEL_SCALE_16G = 3
}MPU9250Accel_Scale;

typedef enum{
    GYRO_SCALE_250DPS  = 0,
    GYRO_SCALE_500DPS  = 1,
    GYRO_SCALE_1000DPS = 2,
    GYRO_SCALE_2000DPS = 3
}MPU9250Gyro_Scale;

typedef enum{
	DLPF_250HZ = 0x00,
	DLPF_184HZ = 0x01,
	DLPF_92HZ  = 0x02,
	DLPF_41HZ  = 0x03,
	DLPF_20HZ  = 0x04,
	DLPF_10HZ  = 0x05,
	DLPF_5HZ   = 0x06
}MPU9250_DLPF;

typedef enum{
	MPU_OK         = 0,
	MPU_ERR_I2C    = 1,
	MPU_ERR_WHOAMI = 2,
	MPU_ERR_MOTION = 3,
	MPU_ERR_PARAM  = 4,
	MPU_ERR_SPI    = 5
}MPU9250_Status;

#ifdef MPU9250_USE_SPI
  #define MPU_ERR_BUS               MPU_ERR_SPI
#else
  #define MPU_ERR_BUS               MPU_ERR_I2C
#endif

typedef struct{
    MPU9250Accel_Scale aScale;
    float aMult;
    int16_t Accel_Raw[3];
    float Ax, Ay, Az;
}MPU9250_Accel_t;

typedef struct{
    MPU9250Gyro_Scale gScale;
    int16_t Gyro_Raw[3];
    float gMult;
    float Gx, Gy, Gz;
}MPU9250_Gyro_t;

typedef struct{
	 float aBias[3];
	 float aScaleCorr[3];

	 float gBias[3];
	 float gBiasTemp;
}MPU9250_filter_t;

typedef struct{
#ifdef MPU9250_USE_SPI
	SPI_HandleTypeDef *hspi;
	GPIO_TypeDef      *csPort;   /* port of the CS pin  (e.g. GPIOA) */
	uint16_t           csPin;    /* CS pin              (e.g. GPIO_PIN_4) */
#else
	I2C_HandleTypeDef *hi2c;
#endif

	MPU9250_Accel_t accel_p;
	MPU9250_Gyro_t gyro_p;
	MPU9250_filter_t filter_p;
	MPU9250_DLPF dlpf_p;

	int16_t Temprature_Raw;
	float Temprature;

	float actualRateHz;

}MPU9250_Param_t;

/* SPI ayarlari (CubeMX): Full-Duplex Master, 8 bit, MSB First,
 * CPOL = High, CPHA = 2 Edge (Mode 3), NSS = Software, hiz en fazla 1 MHz.
 * CS pini GPIO_Output ve baslangicta HIGH olmali. */
#ifdef MPU9250_USE_SPI
MPU9250_Status MPU9250_Init(MPU9250_Param_t *mpu, SPI_HandleTypeDef *hspi,
                            GPIO_TypeDef *csPort, uint16_t csPin,
                            MPU9250Accel_Scale aScaleSelect, MPU9250Gyro_Scale gScaleSelect,
                            MPU9250_DLPF dlpf, uint16_t sampleRateHz);
#else
MPU9250_Status MPU9250_Init(MPU9250_Param_t *mpu, I2C_HandleTypeDef *hi2c,
                            MPU9250Accel_Scale aScaleSelect, MPU9250Gyro_Scale gScaleSelect,
                            MPU9250_DLPF dlpf, uint16_t sampleRateHz);
#endif

MPU9250_Status MPU9250_CalibrateGyro(MPU9250_Param_t *mpu, uint16_t samples);

MPU9250_Status MPU9250_QuickAccelScale(MPU9250_Param_t *mpu, uint16_t samples);
MPU9250_Status MPU9250_CalibrateAccelAxis(MPU9250_Param_t *mpu, uint8_t axis, uint8_t positive,
                                          uint16_t samples, float *outAvg);

void MPU9250_ApplyAccelCal(MPU9250_Param_t *mpu, const float minG[3], const float maxG[3]);

MPU9250_Status MPU9250_Read_All(MPU9250_Param_t *mpu);

MPU9250_Status MPU9250_WriteRegister(MPU9250_Param_t *mpu, uint8_t reg, uint8_t val);
MPU9250_Status MPU9250_ReadRegister(MPU9250_Param_t *mpu, uint8_t reg, uint8_t *buf, uint16_t len);

#endif /* INC_MODULEDRIVERS_MPU9250_H_ */
