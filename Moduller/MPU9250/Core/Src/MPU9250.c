/*
 * MPU9250.c
 *
 *  Created on: Sep 7, 2026
 */

#include <MPU9250.h>


typedef struct {
    uint8_t reg_value;
    float   lsb_value;
} Scale_Config_t;

static const Scale_Config_t Accel_Config[4] = {
    {0x00, 16384.0f},
    {0x08,  8192.0f},
    {0x10,  4096.0f},
    {0x18,  2048.0f}
};

static const Scale_Config_t Gyro_Config[4] = {
    {0x00, 131.0f},
    {0x08,  65.5f},
    {0x10,  32.8f},
    {0x18,  16.4f}
};

/* Hat katmani: surucunun geri kalani sadece prvWriteReg / prvReadReg kullanir */
#ifdef MPU9250_USE_SPI

/* CS elle surulur. Adres otomatik arttigi icin 14 byte tek seferde okunur. */
static void prvCsLow(MPU9250_Param_t *mpu)
{
	HAL_GPIO_WritePin(mpu->csPort, mpu->csPin, GPIO_PIN_RESET);
}

static void prvCsHigh(MPU9250_Param_t *mpu)
{
	HAL_GPIO_WritePin(mpu->csPort, mpu->csPin, GPIO_PIN_SET);
}

static MPU9250_Status prvWriteReg(MPU9250_Param_t *mpu, uint8_t reg, uint8_t val)
{
	uint8_t tx[2];
	HAL_StatusTypeDef st;

	if(mpu == NULL || mpu->hspi == NULL || mpu->csPort == NULL) return MPU_ERR_PARAM;

	tx[0] = (uint8_t)(reg & (uint8_t)(~MPU9250_SPI_READ_BIT));   /* write -> MSB 0 */
	tx[1] = val;

	prvCsLow(mpu);
	st = HAL_SPI_Transmit(mpu->hspi, tx, 2, MPU9250_SPI_TO);
	prvCsHigh(mpu);

	return (st == HAL_OK) ? MPU_OK : MPU_ERR_SPI;
}

static MPU9250_Status prvReadReg(MPU9250_Param_t *mpu, uint8_t reg, uint8_t *buf, uint16_t len)
{
	uint8_t addr;
	HAL_StatusTypeDef st;

	if(mpu == NULL || mpu->hspi == NULL || mpu->csPort == NULL) return MPU_ERR_PARAM;
	if(buf == NULL || len == 0U)                                return MPU_ERR_PARAM;

	addr = (uint8_t)(reg | MPU9250_SPI_READ_BIT);                /* read -> MSB 1 */

	prvCsLow(mpu);
	st = HAL_SPI_Transmit(mpu->hspi, &addr, 1, MPU9250_SPI_TO);
	if(st == HAL_OK)
		st = HAL_SPI_Receive(mpu->hspi, buf, len, MPU9250_SPI_TO);
	prvCsHigh(mpu);

	return (st == HAL_OK) ? MPU_OK : MPU_ERR_SPI;
}

/* SPI modunda sensorun I2C arayuzu kapatilmali, reset bu biti sildigi icin
 * her resetten sonra tekrar yaziliyor. */
static MPU9250_Status prvBusPrepare(MPU9250_Param_t *mpu)
{
	if(mpu == NULL || mpu->csPort == NULL) return MPU_ERR_PARAM;

	prvCsHigh(mpu);
	HAL_Delay(2);
	return prvWriteReg(mpu, USER_CTRL, UC_I2C_IF_DIS);
}

#else

static MPU9250_Status prvWriteReg(MPU9250_Param_t *mpu, uint8_t reg, uint8_t val)
{
	if(mpu == NULL || mpu->hi2c == NULL) return MPU_ERR_PARAM;

	if(HAL_I2C_Mem_Write(mpu->hi2c, MPU9250_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
	                     &val, 1, MPU9250_I2C_TO) != HAL_OK)
		return MPU_ERR_I2C;
	return MPU_OK;
}

static MPU9250_Status prvReadReg(MPU9250_Param_t *mpu, uint8_t reg, uint8_t *buf, uint16_t len)
{
	if(mpu == NULL || mpu->hi2c == NULL) return MPU_ERR_PARAM;
	if(buf == NULL || len == 0U)         return MPU_ERR_PARAM;

	if(HAL_I2C_Mem_Read(mpu->hi2c, MPU9250_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
	                    buf, len, MPU9250_I2C_TO) != HAL_OK)
		return MPU_ERR_I2C;
	return MPU_OK;
}

static MPU9250_Status prvBusPrepare(MPU9250_Param_t *mpu)
{
	if(mpu == NULL || mpu->hi2c == NULL) return MPU_ERR_PARAM;
	return MPU_OK;
}

#endif /* MPU9250_USE_SPI */

MPU9250_Status MPU9250_WriteRegister(MPU9250_Param_t *mpu, uint8_t reg, uint8_t val)
{
	return prvWriteReg(mpu, reg, val);
}

MPU9250_Status MPU9250_ReadRegister(MPU9250_Param_t *mpu, uint8_t reg, uint8_t *buf, uint16_t len)
{
	return prvReadReg(mpu, reg, buf, len);
}

static MPU9250_Status prvMPU9250_Sens_Select(MPU9250_Param_t *mpu, MPU9250Accel_Scale aScale, MPU9250Gyro_Scale  gScale){
    if(mpu == NULL)                              return MPU_ERR_PARAM;
    if((uint8_t)aScale > ACCEL_SCALE_16G)        return MPU_ERR_PARAM;
    if((uint8_t)gScale > GYRO_SCALE_2000DPS)     return MPU_ERR_PARAM;

    mpu->accel_p.aScale = aScale;
    mpu->gyro_p.gScale  = gScale;

    mpu->accel_p.aMult = 1.0f / Accel_Config[aScale].lsb_value;
    mpu->gyro_p.gMult  = 1.0f / Gyro_Config[gScale].lsb_value;

    if(prvWriteReg(mpu, ACCEL_CONFIG,
                   Accel_Config[aScale].reg_value) != MPU_OK)
        return MPU_ERR_BUS;

    if(prvWriteReg(mpu, GYRO_CONFIG,
                   Gyro_Config[gScale].reg_value) != MPU_OK)
        return MPU_ERR_BUS;

    return MPU_OK;
}

static void prvMPU9250_SetDefaultCal(MPU9250_Param_t *mpu)
{
	for(int i = 0; i < 3; i++){
		mpu->filter_p.aBias[i]      = 0.0f;
		mpu->filter_p.aScaleCorr[i] = 1.0f;
		mpu->filter_p.gBias[i]      = 0.0f;
	}
	mpu->filter_p.gBiasTemp = 25.0f;
}

#ifdef MPU9250_USE_SPI
MPU9250_Status MPU9250_Init(MPU9250_Param_t *mpu, SPI_HandleTypeDef *hspi,
                            GPIO_TypeDef *csPort, uint16_t csPin,
                            MPU9250Accel_Scale aScaleSelect, MPU9250Gyro_Scale gScaleSelect,
                            MPU9250_DLPF dlpf, uint16_t sampleRateHz){
#else
MPU9250_Status MPU9250_Init(MPU9250_Param_t *mpu, I2C_HandleTypeDef *hi2c,
                            MPU9250Accel_Scale aScaleSelect, MPU9250Gyro_Scale gScaleSelect,
                            MPU9250_DLPF dlpf, uint16_t sampleRateHz){
#endif
	uint8_t check;
	uint8_t div;
	MPU9250_Status st;

	if(mpu == NULL) return MPU_ERR_PARAM;

#ifdef MPU9250_USE_SPI
	if(hspi == NULL || csPort == NULL) return MPU_ERR_PARAM;
	mpu->hspi   = hspi;
	mpu->csPort = csPort;
	mpu->csPin  = csPin;
#else
	if(hi2c == NULL) return MPU_ERR_PARAM;
	mpu->hi2c = hi2c;
#endif

	mpu->dlpf_p = dlpf;

	prvMPU9250_SetDefaultCal(mpu);

	if(prvBusPrepare(mpu) != MPU_OK) return MPU_ERR_BUS;

	for(int attempt = 0; ; attempt++){
		if(prvReadReg(mpu, WHO_AM_I, &check, 1) == MPU_OK){
			if(check == WHO_AM_I_VAL) break;
		}
		if(attempt == 10) return MPU_ERR_WHOAMI;
		HAL_Delay(10);
	}

	if(prvWriteReg(mpu, PWR_MGMT_1, H_RESET) != MPU_OK) return MPU_ERR_BUS;
	HAL_Delay(100);

	if(prvBusPrepare(mpu) != MPU_OK) return MPU_ERR_BUS;

	if(prvWriteReg(mpu, PWR_MGMT_1, CLKSEL_AUTO) != MPU_OK) return MPU_ERR_BUS;
	HAL_Delay(10);

	if(prvWriteReg(mpu, PWR_MGMT_2, 0x00) != MPU_OK) return MPU_ERR_BUS;
	if(prvWriteReg(mpu, CONFIG, (uint8_t)dlpf) != MPU_OK) return MPU_ERR_BUS;

	/* sample rate divider */
	{
		uint32_t internalRate;
		uint32_t local_div;

		internalRate = ((uint8_t)dlpf >= 1U && (uint8_t)dlpf <= 6U) ? 1000U : 8000U;
		if(sampleRateHz == 0) sampleRateHz = 500;
		if((uint32_t)sampleRateHz > internalRate) sampleRateHz = (uint16_t)internalRate;

		local_div = internalRate / (uint32_t) sampleRateHz;
		local_div -= 1U;
		if(local_div > 255U) local_div = 255U;
		div = (uint8_t)local_div;

		mpu->actualRateHz = (float)internalRate / (float)(1U + local_div);
	}
	if(prvWriteReg(mpu, SMPLRT_DIV, div) != MPU_OK) return MPU_ERR_BUS;

	st = prvMPU9250_Sens_Select(mpu, aScaleSelect, gScaleSelect);
	if(st != MPU_OK) return st;

	if(prvWriteReg(mpu, ACCEL_CONFIG_2, (uint8_t)dlpf) != MPU_OK) return MPU_ERR_BUS;
	if(prvWriteReg(mpu, INT_PIN_CFG, INT_ANYRD_2CLEAR) != MPU_OK) return MPU_ERR_BUS;
	if(prvWriteReg(mpu, INT_ENABLE,  RAW_RDY_EN) != MPU_OK) return MPU_ERR_BUS;
	HAL_Delay(10);

	return MPU_OK;
}

static MPU9250_Status prvMPU9250_Read_Raw(MPU9250_Param_t *mpu){
	uint8_t buf[14];

	if(prvReadReg(mpu, ACCEL_XOUT_H, buf, 14) != MPU_OK)
		return MPU_ERR_BUS;

	mpu->accel_p.Accel_Raw[0]   = (int16_t)((uint16_t)buf[0]  << 8 | buf[1]);
	mpu->accel_p.Accel_Raw[1]   = (int16_t)((uint16_t)buf[2]  << 8 | buf[3]);
	mpu->accel_p.Accel_Raw[2]   = (int16_t)((uint16_t)buf[4]  << 8 | buf[5]);

	mpu->Temprature_Raw = (int16_t)((uint16_t)buf[6]  << 8 | buf[7]);

	mpu->gyro_p.Gyro_Raw[0]    = (int16_t)((uint16_t)buf[8]  << 8 | buf[9]);
	mpu->gyro_p.Gyro_Raw[1]    = (int16_t)((uint16_t)buf[10] << 8 | buf[11]);
	mpu->gyro_p.Gyro_Raw[2]    = (int16_t)((uint16_t)buf[12] << 8 | buf[13]);

	return MPU_OK;
}

MPU9250_Status MPU9250_Read_All(MPU9250_Param_t *mpu)
{
	if(prvMPU9250_Read_Raw(mpu) != MPU_OK) return MPU_ERR_BUS;

	mpu->accel_p.Ax = ((float)mpu->accel_p.Accel_Raw[0] * mpu->accel_p.aMult - mpu->filter_p.aBias[0])
							* mpu->filter_p.aScaleCorr[0];

	mpu->accel_p.Ay = ((float)mpu->accel_p.Accel_Raw[1] * mpu->accel_p.aMult - mpu->filter_p.aBias[1])
							* mpu->filter_p.aScaleCorr[1];

	mpu->accel_p.Az = ((float)mpu->accel_p.Accel_Raw[2] * mpu->accel_p.aMult - mpu->filter_p.aBias[2])
							* mpu->filter_p.aScaleCorr[2];

	mpu->Temprature = ((float)mpu->Temprature_Raw / MPU9250_TEMP_SENS) + MPU9250_TEMP_OFFSET;

	mpu->gyro_p.Gx = ((float)mpu->gyro_p.Gyro_Raw[0] * mpu->gyro_p.gMult) - mpu->filter_p.gBias[0];
	mpu->gyro_p.Gy = ((float)mpu->gyro_p.Gyro_Raw[1] * mpu->gyro_p.gMult) - mpu->filter_p.gBias[1];
	mpu->gyro_p.Gz = ((float)mpu->gyro_p.Gyro_Raw[2] * mpu->gyro_p.gMult) - mpu->filter_p.gBias[2];

	return MPU_OK;
}

static uint32_t prvSamplePeriodMs(const MPU9250_Param_t *mpu)
{
	if(mpu->actualRateHz <= 0.0f) return 2U;
	return (uint32_t)(1000.0f / mpu->actualRateHz) + 1U;
}

MPU9250_Status MPU9250_CalibrateGyro(MPU9250_Param_t *mpu, uint16_t samples)
{
	float sum[3] = {0.0f, 0.0f, 0.0f};
	float mn[3]  = { 1e9f,  1e9f,  1e9f};
	float mx[3]  = {-1e9f, -1e9f, -1e9f};
	float tempSum = 0.0f;
	float v;
	uint32_t periodMs = prvSamplePeriodMs(mpu);

	if(samples == 0) samples = 1000;

	mpu->filter_p.gBias[0] = mpu->filter_p.gBias[1] = mpu->filter_p.gBias[2] = 0.0f;

	for(uint16_t n = 0; n < samples; n++){
		if(prvMPU9250_Read_Raw(mpu) != MPU_OK) return MPU_ERR_BUS;

		for(int i = 0; i < 3; i++){
			v = (float)mpu->gyro_p.Gyro_Raw[i] * mpu->gyro_p.gMult;
			sum[i] += v;
			if(v < mn[i]) mn[i] = v;
			if(v > mx[i]) mx[i] = v;
		}
		tempSum += ((float)mpu->Temprature_Raw / MPU9250_TEMP_SENS) + MPU9250_TEMP_OFFSET;
		HAL_Delay(periodMs);
	}

	for(int i = 0; i < 3; i++){
		if((mx[i] - mn[i]) > 5.0f) return MPU_ERR_MOTION;
	}

	for(int i = 0; i < 3; i++)
		mpu->filter_p.gBias[i] = sum[i] / (float)samples;

	mpu->filter_p.gBiasTemp = tempSum / (float)samples;

	return MPU_OK;
}

/* Kart dururken |a| her yonde 1 g olmali. Olculen degerin tersi uc eksene
 * birden olcek olarak yazilir. Eksenler farkli hataliysa ya da ofset varsa
 * 6 nokta kalibrasyonu gerekir (CalibrateAccelAxis + ApplyAccelCal). */
MPU9250_Status MPU9250_QuickAccelScale(MPU9250_Param_t *mpu, uint16_t samples)
{
	float sum = 0.0f;
	float mn  =  1e9f;
	float mx  = -1e9f;
	float v, avg;
	uint32_t periodMs = prvSamplePeriodMs(mpu);
	uint16_t n;
	uint16_t ok = 0;

	if(samples == 0) samples = 200;

	/* Read_All eski katsayiyi uyguladigi icin once 1.0 yapiliyor */
	for(n = 0; n < 3; n++) mpu->filter_p.aScaleCorr[n] = 1.0f;

	for(n = 0; n < samples; n++){
		if(MPU9250_Read_All(mpu) == MPU_OK){
			v = sqrtf(mpu->accel_p.Ax * mpu->accel_p.Ax +
			          mpu->accel_p.Ay * mpu->accel_p.Ay +
			          mpu->accel_p.Az * mpu->accel_p.Az);
			sum += v;
			if(v < mn) mn = v;
			if(v > mx) mx = v;
			ok++;
		}
		HAL_Delay(periodMs);
	}

	if(ok < 10U) return MPU_ERR_BUS;

	/* olcum sirasinda kart oynadi */
	if((mx - mn) > 0.10f) return MPU_ERR_MOTION;

	avg = sum / (float)ok;

	if(avg < 0.5f || avg > 1.5f) return MPU_ERR_PARAM;

	for(n = 0; n < 3; n++) mpu->filter_p.aScaleCorr[n] = 1.0f / avg;

	return MPU_OK;
}

/* 6 nokta kalibrasyonunun tek olcumu. Eksen yukari (positive=1) veya asagi
 * bakarken cagrilir, ortalamayi outAvg ile verir. 6 olcumden sonra
 * MPU9250_ApplyAccelCal kullanilir. Ham veriden olcer. */
MPU9250_Status MPU9250_CalibrateAccelAxis(MPU9250_Param_t *mpu, uint8_t axis, uint8_t positive,
                                          uint16_t samples, float *outAvg)
{
	float sum = 0.0f;
	float mn  =  1e9f;
	float mx  = -1e9f;
	float v;
	uint32_t periodMs = prvSamplePeriodMs(mpu);
	uint16_t n;
	uint16_t ok = 0;

	if(axis > 2 || outAvg == NULL) return MPU_ERR_PARAM;
	if(samples == 0) samples = 300;

	for(n = 0; n < samples; n++){
		if(prvMPU9250_Read_Raw(mpu) == MPU_OK){
			v = (float)mpu->accel_p.Accel_Raw[axis] * mpu->accel_p.aMult;
			sum += v;
			if(v < mn) mn = v;
			if(v > mx) mx = v;
			ok++;
		}
		HAL_Delay(periodMs);
	}

	if(ok < 10U) return MPU_ERR_BUS;

	/* reddedilse bile deger gorulebilsin */
	*outAvg = sum / (float)ok;

	/* kart oynadiysa olcum gecersiz */
	if((mx - mn) > 0.10f) return MPU_ERR_MOTION;

	/* Yanlis yuz kontrolu. Kalibresiz sensorde ofset buyuk olabildigi icin
	 * sinir genis tutuldu (0.7 = cos45). */
	if(positive){
		if(*outAvg <  0.7f || *outAvg >  1.3f) return MPU_ERR_PARAM;
	}else{
		if(*outAvg > -0.7f || *outAvg < -1.3f) return MPU_ERR_PARAM;
	}

	return MPU_OK;
}

/* bias = (max+min)/2, olcek = 1 / ((max-min)/2) */
void MPU9250_ApplyAccelCal(MPU9250_Param_t *mpu, const float minG[3], const float maxG[3])
{
	for(int i = 0; i < 3; i++){
		float half = (maxG[i] - minG[i]) * 0.5f;

		mpu->filter_p.aBias[i]      = (maxG[i] + minG[i]) * 0.5f;
		mpu->filter_p.aScaleCorr[i] = (fabsf(half) > 0.1f) ? (1.0f / half) : 1.0f;
	}
}
