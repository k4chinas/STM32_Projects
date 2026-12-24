/*
 * MPU9250_Adress.h
 *
 *  Created on: Sep 3, 2026
 */



#ifndef INC_MPU9250_ADRESS_H_
#define INC_MPU9250_ADRESS_H_


/* DEVICE ADDRESS */
#define MPU9250_ADDR_AD0_LOW        (0x68 << 1)
#define MPU9250_ADDR_AD0_HIGH       (0x69 << 1)


/* GYRO SELF-TEST REGISTERS */
#define SELF_TEST_X_GYRO            0x00
#define SELF_TEST_Y_GYRO            0x01
#define SELF_TEST_Z_GYRO            0x02


/* ACCEL SELF-TEST REGISTERS */
#define SELF_TEST_X_ACCEL           0x0D
#define SELF_TEST_Y_ACCEL           0x0E
#define SELF_TEST_Z_ACCEL           0x0F


/* GYRO OFFSET REGISTERS */
#define XG_OFFSET_H                 0x13
#define XG_OFFSET_L                 0x14
#define YG_OFFSET_H                 0x15
#define YG_OFFSET_L                 0x16
#define ZG_OFFSET_H                 0x17
#define ZG_OFFSET_L                 0x18


/* CONFIGURATION REGISTERS */
#define SMPLRT_DIV                  0x19
#define CONFIG                      0x1A
#define GYRO_CONFIG                 0x1B
#define ACCEL_CONFIG                0x1C
#define ACCEL_CONFIG_2              0x1D


/* LOW POWER / WAKE-ON-MOTION */
#define LP_ACCEL_ODR                0x1E
#define WOM_THR                     0x1F


/* FIFO ENABLE */
#define FIFO_EN                     0x23


/* I2C MASTER CONTROL */
#define I2C_MST_CTRL                0x24


/* I2C SLAVE 0 CONTROL */
#define I2C_SLV0_ADDR               0x25
#define I2C_SLV0_REG                0x26
#define I2C_SLV0_CTRL               0x27


/* I2C SLAVE 1 CONTROL */
#define I2C_SLV1_ADDR               0x28
#define I2C_SLV1_REG                0x29
#define I2C_SLV1_CTRL               0x2A


/* I2C SLAVE 2 CONTROL */
#define I2C_SLV2_ADDR               0x2B
#define I2C_SLV2_REG                0x2C
#define I2C_SLV2_CTRL               0x2D


/* I2C SLAVE 3 CONTROL */
#define I2C_SLV3_ADDR               0x2E
#define I2C_SLV3_REG                0x2F
#define I2C_SLV3_CTRL               0x30


/* I2C SLAVE 4 CONTROL */
#define I2C_SLV4_ADDR               0x31
#define I2C_SLV4_REG                0x32
#define I2C_SLV4_DO                 0x33
#define I2C_SLV4_CTRL               0x34
#define I2C_SLV4_DI                 0x35


/* I2C MASTER STATUS */
#define I2C_MST_STATUS              0x36


/* INTERRUPT REGISTERS */
#define INT_PIN_CFG                 0x37
#define INT_ENABLE                  0x38
#define INT_STATUS                  0x3A


/* INT_PIN_CFG BITS */
#define ACTL                        0x80
#define OPEN                        0x40
#define LATCH_INT_EN                0x20
#define INT_ANYRD_2CLEAR            0x10
#define ACTL_FSYNC                  0x08
#define FSYNC_INT_MODE_EN           0x04
#define BYPASS_EN                   0x02


/* INT_ENABLE / INT_STATUS BITS */
#define WOM_EN                      0x40
#define FIFO_OVERFLOW_EN            0x10
#define FSYNC_INT_EN                0x08
#define RAW_RDY_EN                  0x01


/* ACCELEROMETER MEASUREMENTS */
#define ACCEL_XOUT_H                0x3B
#define ACCEL_XOUT_L                0x3C
#define ACCEL_YOUT_H                0x3D
#define ACCEL_YOUT_L                0x3E
#define ACCEL_ZOUT_H                0x3F
#define ACCEL_ZOUT_L                0x40


/* TEMPERATURE MEASUREMENT */
#define TEMP_OUT_H                  0x41
#define TEMP_OUT_L                  0x42


/* GYROSCOPE MEASUREMENTS */
#define GYRO_XOUT_H                 0x43
#define GYRO_XOUT_L                 0x44
#define GYRO_YOUT_H                 0x45
#define GYRO_YOUT_L                 0x46
#define GYRO_ZOUT_H                 0x47
#define GYRO_ZOUT_L                 0x48


/* EXTERNAL SENSOR DATA */
#define EXT_SENS_DATA_00            0x49
#define EXT_SENS_DATA_01            0x4A
#define EXT_SENS_DATA_02            0x4B
#define EXT_SENS_DATA_03            0x4C
#define EXT_SENS_DATA_04            0x4D
#define EXT_SENS_DATA_05            0x4E
#define EXT_SENS_DATA_06            0x4F
#define EXT_SENS_DATA_07            0x50
#define EXT_SENS_DATA_08            0x51
#define EXT_SENS_DATA_09            0x52
#define EXT_SENS_DATA_10            0x53
#define EXT_SENS_DATA_11            0x54
#define EXT_SENS_DATA_12            0x55
#define EXT_SENS_DATA_13            0x56
#define EXT_SENS_DATA_14            0x57
#define EXT_SENS_DATA_15            0x58
#define EXT_SENS_DATA_16            0x59
#define EXT_SENS_DATA_17            0x5A
#define EXT_SENS_DATA_18            0x5B
#define EXT_SENS_DATA_19            0x5C
#define EXT_SENS_DATA_20            0x5D
#define EXT_SENS_DATA_21            0x5E
#define EXT_SENS_DATA_22            0x5F
#define EXT_SENS_DATA_23            0x60


/* I2C SLAVE DATA OUT */
#define I2C_SLV0_DO                 0x63
#define I2C_SLV1_DO                 0x64
#define I2C_SLV2_DO                 0x65
#define I2C_SLV3_DO                 0x66


/* I2C MASTER DELAY CONTROL */
#define I2C_MST_DELAY_CTRL          0x67


/* SIGNAL PATH RESET */
#define SIGNAL_PATH_RESET           0x68

#define GYRO_RST                    0x04
#define ACCEL_RST                   0x02
#define TEMP_RST                    0x01


/* ACCEL INTERRUPT CONTROL */
#define MOT_DETECT_CTRL             0x69

#define ACCEL_INTEL_EN              0x80
#define ACCEL_INTEL_MODE            0x40


/* USER CONTROL */
#define USER_CTRL                   0x6A

#define UC_FIFO_EN                  0x40
#define UC_I2C_MST_EN               0x20
#define UC_I2C_IF_DIS               0x10
#define UC_FIFO_RST                 0x04
#define UC_I2C_MST_RST              0x02
#define UC_SIG_COND_RST             0x01


/* POWER MANAGEMENT */
#define PWR_MGMT_1                  0x6B
#define PWR_MGMT_2                  0x6C


/* PWR_MGMT_1 BITS */
#define H_RESET                     0x80
#define SLEEP                       0x40
#define CYCLE                       0x20
#define GYRO_STANDBY                0x10
#define PD_PTAT                     0x08
#define CLKSEL_INTERNAL             0x00
#define CLKSEL_AUTO                 0x01
#define CLKSEL_STOP                 0x07


/* PWR_MGMT_2 BITS */
#define DISABLE_XA                  0x20
#define DISABLE_YA                  0x10
#define DISABLE_ZA                  0x08
#define DISABLE_XG                  0x04
#define DISABLE_YG                  0x02
#define DISABLE_ZG                  0x01


/* FIFO REGISTERS */
#define FIFO_COUNTH                 0x72
#define FIFO_COUNTL                 0x73
#define FIFO_R_W                    0x74


/* WHO AM I */
#define WHO_AM_I                    0x75
#define WHO_AM_I_VAL                0x71


/* ACCEL OFFSET REGISTERS */
#define XA_OFFSET_H                 0x77
#define XA_OFFSET_L                 0x78
#define YA_OFFSET_H                 0x7A
#define YA_OFFSET_L                 0x7B
#define ZA_OFFSET_H                 0x7D
#define ZA_OFFSET_L                 0x7E


/* FULL SCALE SELECT */



/* SENSITIVITY SCALE FACTORS */



/* TEMPERATURE CONSTANTS */
#define MPU9250_TEMP_SENS           333.87f
#define MPU9250_TEMP_OFFSET         21.0f


#endif /* INC_MPU9250_ADRESS_H_ */
