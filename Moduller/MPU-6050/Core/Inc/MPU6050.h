/*
 * MPU6050.h
 *
 *  Created on: Dec 27, 2025
 */

#ifndef INC_MPU6050_H_
#define INC_MPU6050_H_

#include "stdio.h"
#include "stdlib.h"
#include "main.h"
#include "math.h"
#include <MPU6050_addr.h>

typedef enum {
	MPU6050_OK = 0,
	MPU6050_ERR_I2C,
	MPU6050_ERR_ID
}MPU6050_Status;

typedef struct {
	I2C_HandleTypeDef *hi2c;

    Accel_Scale aScale;
    Gyro_Scale gScale;

    float aMult; // Multiplier converting raw data to g
    float gMult; // Multiplier converting raw data to dps

	int16_t Accel_Raw[3];
	int16_t Gyro_Raw[3];

	float Ax, Ay, Az;
	float Gx, Gy, Gz;

    float Temperature;

	float Angle_X;  // Angle around the X axis (Roll)
	float Angle_Y; // Angle around the Y axis (Pitch)
}MPU6050;

MPU6050_Status MPU6050_Init(MPU6050 *mpu, I2C_HandleTypeDef *hi2c, Accel_Scale afs_sens, Gyro_Scale fs_sens, DLPF_CFG dlpf, int Period_Hz);

MPU6050_Status MPU6050_Read_Gyro(MPU6050 *mpu);
MPU6050_Status MPU6050_Read_Accel(MPU6050 *mpu);
MPU6050_Status MPU6050_Read_Temp(MPU6050 *mpu);
MPU6050_Status MPU6050_Read_All(MPU6050 *mpu);

void MPU6050_Calculate_Angles(MPU6050 *mpu, double dt); // dt saniye cinsinden

#endif /* INC_MPU6050_H_ */
