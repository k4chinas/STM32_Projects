/*
 * QMC5883L_Address.h
 *
 *  Created on: Sep 7, 2026
 */

#ifndef INC_MODULEDRIVERS_QMC5883L_ADDRESS_H_
#define INC_MODULEDRIVERS_QMC5883L_ADDRESS_H_

#include <HAL_Libs.h>

#define QMC5883L_ADDR               (0x0D << 1)

#define QMC_X_LSB                   0x00
#define QMC_X_MSB                   0x01
#define QMC_Y_LSB                   0x02
#define QMC_Y_MSB                   0x03
#define QMC_Z_LSB                   0x04
#define QMC_Z_MSB                   0x05

#define QMC_STATUS                  0x06
#define QMC_STATUS_DRDY             0x01    /* Data Ready Register */
#define QMC_STATUS_OVL              0x02    /* Overflow flag */
#define QMC_STATUS_DOR              0x04    /* Data Skip */

#define QMC_TEMP_LSB                0x07
#define QMC_TEMP_MSB                0x08

/* KONTROL 1 : OSR[7:6] | RNG[5:4] | ODR[3:2] | MODE[1:0] */
#define QMC_CONTROL1                0x09

/* KONTROL 2 : SOFT_RST[7] | ROL_PNT[6] | INT_ENB[0] */
#define QMC_CONTROL2                0x0A
#define QMC_CTRL2_SOFT_RST          0x80
#define QMC_CTRL2_ROL_PNT           0x40
#define QMC_CTRL2_INT_ENB           0x01

#define QMC_SET_RESET_PERIOD        0x0B

/* CIP ID */
#define QMC_CHIP_ID                 0x0D
#define QMC_CHIP_ID_VAL             0xFF

/* HASSASIYET  [uT / LSB]
 *   1 Gauss = 100 uT
 *   2G aralik: 12000 LSB/G  ->  100/12000 = 0.008333 uT/LSB
 *   8G aralik:  3000 LSB/G  ->  100/3000  = 0.033333 uT/LSB
 * Dunya alani ~50 uT, 2G yeterli. Yakinda motor/miknatis varsa 8G sec. */
#define QMC_SENS_2G                 0.0083333f
#define QMC_SENS_8G                 0.0333333f

#endif /* INC_MODULEDRIVERS_QMC5883L_ADDRESS_H_ */
