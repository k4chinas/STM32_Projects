/*
 * QMC5883L.c
 *
 *  Created on: Sep 7, 2026
 */
#include <QMC5883L.h>

#define QMC5883L_I2C_TO     50U

#define QMC_FIELD_MIN_UT    20.0f
#define QMC_FIELD_MAX_UT    75.0f

static QMC5883L_Status prvWriteReg(QMC5883L_Param_t *qmc, uint8_t reg, uint8_t val){
	if(HAL_I2C_Mem_Write(qmc->hi2c, QMC5883L_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
	                     &val, 1, QMC5883L_I2C_TO) != HAL_OK)
		return QMC_ERR_I2C;
	return QMC_OK;
}

static QMC5883L_Status prvReadReg(QMC5883L_Param_t *qmc, uint8_t reg, uint8_t *buf, uint16_t len){
	if(HAL_I2C_Mem_Read(qmc->hi2c, QMC5883L_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
	                    buf, len, QMC5883L_I2C_TO) != HAL_OK)
		return QMC_ERR_I2C;
	return QMC_OK;
}

static void prvSetDefaultCal(QMC5883L_Param_t *qmc){
	for(int i = 0; i < 3; i++){
		qmc->bias[i]  = 0.0f;
		qmc->scale[i] = 1.0f;
	}
}

QMC5883L_Status QMC5883L_Init(QMC5883L_Param_t *qmc, I2C_HandleTypeDef *hi2c,
                              QMC5883L_Samples qsamp, QMC5883L_Range qrange,
                              QMC5883L_DataRate qdatarate, QMC5883L_Mode qmode){
	uint8_t id;
	uint8_t ctrl1;

	qmc->hi2c          = hi2c;
	qmc->ready         = 0;
	qmc->overflowCount = 0;
	qmc->errorCount    = 0;
	qmc->Magnitude     = 0.0f;
	qmc->Mx = qmc->My = qmc->Mz = 0.0f;

	prvSetDefaultCal(qmc);

	if(prvReadReg(qmc, QMC_CHIP_ID, &id, 1) != QMC_OK) return QMC_ERR_I2C;
	if(id != QMC_CHIP_ID_VAL) return QMC_ERR_ID;

	if(prvWriteReg(qmc, QMC_CONTROL2, QMC_CTRL2_SOFT_RST) != QMC_OK) return QMC_ERR_I2C;
	HAL_Delay(10);

	if(prvWriteReg(qmc, QMC_SET_RESET_PERIOD, 0x01) != QMC_OK) return QMC_ERR_I2C;

	ctrl1 = (uint8_t)(((uint8_t)qsamp     << 6) |
	                  ((uint8_t)qrange    << 4) |
	                  ((uint8_t)qdatarate << 2) |
	                   (uint8_t)qmode);

	if(prvWriteReg(qmc, QMC_CONTROL1, ctrl1) != QMC_OK) return QMC_ERR_I2C;

	qmc->sens = (qrange == RANGE_8G) ? QMC_SENS_8G : QMC_SENS_2G;

	HAL_Delay(10);

	return QMC_OK;
}

static QMC5883L_Status prvQMC5883L_ReadRaw(QMC5883L_Param_t *qmc){
	uint8_t buf[6];
	if(prvReadReg(qmc, QMC_X_LSB, buf, 6) != QMC_OK){
		qmc->errorCount++;
		return QMC_ERR_I2C;
	}

	qmc->Raw[0] = (int16_t)((uint16_t)buf[1] << 8 | buf[0]);
	qmc->Raw[1] = (int16_t)((uint16_t)buf[3] << 8 | buf[2]);
	qmc->Raw[2] = (int16_t)((uint16_t)buf[5] << 8 | buf[4]);

	return QMC_OK;
}

QMC5883L_Status QMC5883L_Read(QMC5883L_Param_t *qmc){
	uint8_t st;
	float raw[3];

	qmc->ready = 0;

	if(prvReadReg(qmc, QMC_STATUS, &st, 1) != QMC_OK){
		qmc->errorCount++;
		return QMC_ERR_I2C;
	}

	if(st & QMC_STATUS_OVL){
		qmc->overflowCount++;
		return QMC_ERR_OVERFLOW;
	}
	if(!(st & QMC_STATUS_DRDY)) return QMC_NO_DATA;

	if(prvQMC5883L_ReadRaw(qmc) != QMC_OK) return QMC_ERR_I2C;

	for(int i = 0; i < 3; i++)
		raw[i] = (float)qmc->Raw[i] * qmc->sens;

	qmc->Mx = (raw[0] - qmc->bias[0]) * qmc->scale[0];
	qmc->My = (raw[1] - qmc->bias[1]) * qmc->scale[1];
	qmc->Mz = (raw[2] - qmc->bias[2]) * qmc->scale[2];

	qmc->Magnitude = sqrtf(qmc->Mx * qmc->Mx +
	                       qmc->My * qmc->My +
	                       qmc->Mz * qmc->Mz);

	qmc->ready   = 1;

	return QMC_OK;
}

/*
 * Modul ilk kullanilirken 1 kere calistirilir. Sure boyunca modul her
 * yonde cevrilmeli. Bulunan bias/scale degerleri main.c'ye yazilir.
 */
QMC5883L_Status QMC5883L_Calibrate(QMC5883L_Param_t *qmc, uint32_t durationMs)
{
	float mn[3] = { 1e9f,  1e9f,  1e9f};
	float mx[3] = {-1e9f, -1e9f, -1e9f};
	float rad[3];
	float radAvg = 0.0f;
	float raw;
	uint8_t st;
	uint32_t t0;
	uint32_t samples = 0;

	if(durationMs == 0U) durationMs = 20000U;

	/* Raw[] kullanildigi icin eski bias/scale olcumu etkilemiyor.
	 * Kalibrasyon yarida kalirsa eski katsayilar duruyor. */

	t0 = HAL_GetTick();
	while((HAL_GetTick() - t0) < durationMs){

		if(prvReadReg(qmc, QMC_STATUS, &st, 1) != QMC_OK){
			qmc->errorCount++;
		}
		else if(st & QMC_STATUS_OVL){
			qmc->overflowCount++;
		}
		else if(st & QMC_STATUS_DRDY){
			if(prvQMC5883L_ReadRaw(qmc) == QMC_OK){
				for(int i = 0; i < 3; i++){
					raw = (float)qmc->Raw[i] * qmc->sens;
					if(raw < mn[i]) mn[i] = raw;
					if(raw > mx[i]) mx[i] = raw;
				}
				samples++;
			}
		}
		HAL_Delay(10);
	}

	if(samples < 100U) return QMC_NO_DATA;

	for(int i = 0; i < 3; i++){
		if((mx[i] - mn[i]) < 10.0f) return QMC_NO_DATA;
	}

	for(int i = 0; i < 3; i++){
		rad[i]  = (mx[i] - mn[i]) * 0.5f;
		radAvg += rad[i];
	}
	radAvg /= 3.0f;

	if(radAvg < QMC_FIELD_MIN_UT || radAvg > QMC_FIELD_MAX_UT)
		return QMC_ERR_FIELD;

	for(int i = 0; i < 3; i++){
		qmc->bias[i]  = (mx[i] + mn[i]) * 0.5f;
		qmc->scale[i] = (rad[i] > 1.0f) ? (radAvg / rad[i]) : 1.0f;
	}

	return QMC_OK;
}

/* Calibrate ile bir kez olculen katsayilari yukler */
void QMC5883L_ApplyCal(QMC5883L_Param_t *qmc, const float bias[3], const float scale[3])
{
	for(int i = 0; i < 3; i++){
		qmc->bias[i]  = bias[i];
		/* scale 0 gelirse okuma hep 0 olur */
		qmc->scale[i] = (scale[i] > 0.01f) ? scale[i] : 1.0f;
	}
}
