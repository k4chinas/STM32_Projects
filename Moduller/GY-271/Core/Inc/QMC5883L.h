/*
 * QMC5883L.h
 *
 *  Created on: Sep 7, 2026
 */

#ifndef INC_MODULEDRIVERS_QMC5883L_H_
#define INC_MODULEDRIVERS_QMC5883L_H_

#include <HAL_Libs.h>
#include <QMC5883L_Address.h>


typedef enum {
    OSR_512 = 0x00,
    OSR_256 = 0x01,
    OSR_128 = 0x02,
    OSR_64  = 0x03
} QMC5883L_Samples;

typedef enum {
    RANGE_2G = 0x00,
    RANGE_8G = 0x01
} QMC5883L_Range;

typedef enum {
    ODR_10Hz  = 0x00,
    ODR_50Hz  = 0x01,
    ODR_100Hz = 0x02,
    ODR_200Hz = 0x03
} QMC5883L_DataRate;

typedef enum {
    Mode_Standby    = 0x00,
    Mode_Continuous = 0x01
} QMC5883L_Mode;

typedef enum{
	QMC_OK           = 0,
	QMC_ERR_I2C      = 1,
	QMC_ERR_ID       = 2,
	QMC_ERR_OVERFLOW = 3,
	QMC_NO_DATA      = 4,
	QMC_ERR_FIELD    = 5
}QMC5883L_Status;

typedef struct{
	I2C_HandleTypeDef *hi2c;

	int16_t Raw[3];
	float   Mx, My, Mz;
	float   Magnitude;

	float   sens;

	float   bias[3];
	float   scale[3];

	uint8_t ready;
	uint32_t overflowCount;
	uint32_t errorCount;

}QMC5883L_Param_t;


QMC5883L_Status QMC5883L_Init(QMC5883L_Param_t *qmc, I2C_HandleTypeDef *hi2c,
                              QMC5883L_Samples qsamp, QMC5883L_Range qrange,
                              QMC5883L_DataRate qdatarate, QMC5883L_Mode qmode);

QMC5883L_Status QMC5883L_Read(QMC5883L_Param_t *qmc);

QMC5883L_Status QMC5883L_Calibrate(QMC5883L_Param_t *qmc, uint32_t durationMs);

/* Calibrate ile bir kez olculen katsayilari yukler */
void QMC5883L_ApplyCal(QMC5883L_Param_t *qmc, const float bias[3], const float scale[3]);



#endif /* INC_MODULEDRIVERS_QMC5883L_H_ */
