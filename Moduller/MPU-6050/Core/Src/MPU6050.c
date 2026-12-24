/*
 * MPU6050.c
 *
 *  Created on: Dec 27, 2025
 */
#include <MPU6050.h>

static MPU6050_Status MPU6050_Write_Reg(MPU6050 *mpu, uint8_t reg, uint8_t data){
	if(HAL_I2C_Mem_Write(mpu->hi2c, MPU_ADDR, reg, 1, &data, 1, 100) != HAL_OK) return MPU6050_ERR_I2C;
	return MPU6050_OK;
}

static MPU6050_Status MPU6050_Read_Reg(MPU6050 *mpu, uint8_t reg, uint8_t *data, uint16_t len){
	if(HAL_I2C_Mem_Read(mpu->hi2c, MPU_ADDR, reg, 1, data, len, 100) != HAL_OK) return MPU6050_ERR_I2C;
	return MPU6050_OK;
}

void MPU6050_Sensivity_Selector(MPU6050 *mpu, Accel_Scale aScale, Gyro_Scale gScale){
	mpu->aScale = aScale;
	mpu->gScale = gScale;

	//For Acceleration
	switch(aScale) {
	case ACCEL_SCALE_2G:  mpu->aMult = 1.0f / 16384.0f; break;
	case ACCEL_SCALE_4G:  mpu->aMult = 1.0f / 8192.0f;  break;
	case ACCEL_SCALE_8G:  mpu->aMult = 1.0f / 4096.0f;  break;
	case ACCEL_SCALE_16G: mpu->aMult = 1.0f / 2048.0f;  break;
	default: mpu->aMult = 1.0f / 16384.0f; break;
	}

	//For Gyro:
	switch(gScale) {
	case GYRO_SCALE_250DPS:  mpu->gMult = 1.0f / 131.0f;  break;
	case GYRO_SCALE_500DPS:  mpu->gMult = 1.0f / 65.5f;   break;
	case GYRO_SCALE_1000DPS: mpu->gMult = 1.0f / 32.8f;   break;
	case GYRO_SCALE_2000DPS: mpu->gMult = 1.0f / 16.4f;   break;
	default: mpu->gMult = 1.0f / 131.0f; break;
	}
}

static double MPU6050_Accel_Roll(MPU6050 *mpu){
	return atan2(mpu->Ay, mpu->Az) * 57.296;
}

static double MPU6050_Accel_Pitch(MPU6050 *mpu){
	return atan2(-(mpu->Ax), sqrt(mpu->Ay * mpu->Ay + mpu->Az * mpu->Az)) * 57.296;
}

uint8_t Calculate_Sample_Divider(int output_rate, int period_hz) {
    if (period_hz <= 0) return 0;
    int calculated_val = (output_rate / period_hz) - 1;
    if (calculated_val > 255){
        return 0xFF;
    }
    if (calculated_val < 0){
        return 0x00;
    }
    return (uint8_t)calculated_val;
}

MPU6050_Status MPU6050_Config(MPU6050 *mpu, Gyro_Scale fs_sens, Accel_Scale afs_sens, DLPF_CFG dlpf, int Period_Hz){
	int Output_Rate = (dlpf == DLPF_CFG0) ? 8000 : 1000;	// DLPF kapaliyken gyro 8 kHz
	uint8_t SAMPLE_DIV = Calculate_Sample_Divider(Output_Rate, Period_Hz);

	if(MPU6050_Write_Reg(mpu, GYRO_CONFIG, (uint8_t)fs_sens) != MPU6050_OK) return MPU6050_ERR_I2C;
	if(MPU6050_Write_Reg(mpu, CONFIG, (uint8_t)dlpf) != MPU6050_OK) return MPU6050_ERR_I2C;
	if(MPU6050_Write_Reg(mpu, SMPLRT_DIV, SAMPLE_DIV) != MPU6050_OK) return MPU6050_ERR_I2C;
	if(MPU6050_Write_Reg(mpu, ACCEL_CONFIG, (uint8_t)afs_sens) != MPU6050_OK) return MPU6050_ERR_I2C;
	return MPU6050_OK;
}

MPU6050_Status MPU6050_Init(MPU6050 *mpu, I2C_HandleTypeDef *hi2c, Accel_Scale afs_sens, Gyro_Scale fs_sens, DLPF_CFG dlpf, int Period_Hz){
	uint8_t data = 0;
	mpu->hi2c = hi2c;

	if(MPU6050_Read_Reg(mpu, WHO_AM_I, &data, 1) != MPU6050_OK) return MPU6050_ERR_I2C;
	if(data != 0x68) return MPU6050_ERR_ID;

	// Uyku modundan cikar, clock olarak X gyro PLL'i (dahili osilatorden daha kararli)
	if(MPU6050_Write_Reg(mpu, PWR_MGMT_1, 0x01) != MPU6050_OK) return MPU6050_ERR_I2C;
	HAL_Delay(100);

	MPU6050_Sensivity_Selector(mpu, afs_sens, fs_sens);
	if(MPU6050_Config(mpu, fs_sens, afs_sens, dlpf, Period_Hz) != MPU6050_OK) return MPU6050_ERR_I2C;

	// Filtre 0'dan baslamasin diye ilk aciyi ivmeden al
	if(MPU6050_Read_Accel(mpu) != MPU6050_OK) return MPU6050_ERR_I2C;
	mpu->Angle_X = MPU6050_Accel_Roll(mpu);
	mpu->Angle_Y = MPU6050_Accel_Pitch(mpu);
	return MPU6050_OK;
}

MPU6050_Status MPU6050_Read_Gyro(MPU6050 *mpu){
    uint8_t Gyro_Raw[6];
    if(MPU6050_Read_Reg(mpu, GYRO_XOUT_H, Gyro_Raw, 6) != MPU6050_OK) return MPU6050_ERR_I2C;

    mpu->Gyro_Raw[0] = (int16_t)(Gyro_Raw[0] << 8 | Gyro_Raw[1]);
    mpu->Gyro_Raw[1] = (int16_t)(Gyro_Raw[2] << 8 | Gyro_Raw[3]);
    mpu->Gyro_Raw[2] = (int16_t)(Gyro_Raw[4] << 8 | Gyro_Raw[5]);

    mpu->Gx = mpu->Gyro_Raw[0] * mpu->gMult;
    mpu->Gy = mpu->Gyro_Raw[1] * mpu->gMult;
    mpu->Gz = mpu->Gyro_Raw[2] * mpu->gMult;
    return MPU6050_OK;
}

MPU6050_Status MPU6050_Read_Accel(MPU6050 *mpu){
    uint8_t Accel_Raw[6];
    if(MPU6050_Read_Reg(mpu, ACCEL_XOUT_H, Accel_Raw, 6) != MPU6050_OK) return MPU6050_ERR_I2C;

    mpu->Accel_Raw[0] = (int16_t)(Accel_Raw[0] << 8 | Accel_Raw[1]);
    mpu->Accel_Raw[1] = (int16_t)(Accel_Raw[2] << 8 | Accel_Raw[3]);
    mpu->Accel_Raw[2] = (int16_t)(Accel_Raw[4] << 8 | Accel_Raw[5]);

    mpu->Ax = mpu->Accel_Raw[0] * mpu->aMult;
    mpu->Ay = mpu->Accel_Raw[1] * mpu->aMult;
    mpu->Az = mpu->Accel_Raw[2] * mpu->aMult;
    return MPU6050_OK;
}

MPU6050_Status MPU6050_Read_Temp(MPU6050 *mpu){
    uint8_t Temp_Raw[2];
    if(MPU6050_Read_Reg(mpu, TEMP_OUT_H, Temp_Raw, 2) != MPU6050_OK) return MPU6050_ERR_I2C;

    mpu->Temperature = (((int16_t)(Temp_Raw[0] << 8 | Temp_Raw[1])) / 340.0f) + 36.53f;
    return MPU6050_OK;
}

MPU6050_Status MPU6050_Read_All(MPU6050 *mpu){
	if(MPU6050_Read_Accel(mpu) != MPU6050_OK) return MPU6050_ERR_I2C;
	if(MPU6050_Read_Gyro(mpu) != MPU6050_OK) return MPU6050_ERR_I2C;
	return MPU6050_Read_Temp(mpu);
}

// Complementary filtre, dt = iki okuma arasindaki sure (saniye)
void MPU6050_Calculate_Angles(MPU6050 *mpu, double dt){
    double accel_roll = MPU6050_Accel_Roll(mpu);
    double accel_pitch = MPU6050_Accel_Pitch(mpu);

    mpu->Angle_X = 0.96 * (mpu->Angle_X + mpu->Gx * dt) + 0.04 * accel_roll;
    mpu->Angle_Y = 0.96 * (mpu->Angle_Y + mpu->Gy * dt) + 0.04 * accel_pitch;
}
