# MPU-6050

**Türkçe** · [English](#english)

MPU-6050 ivme ve jiroskop sensörünün I2C ile okunması. İki ölçüm complementary filtre ile birleştirilip
roll ve pitch açıları bulunuyor.

| Modül | STM32F407VG |
|---|---|
| SCL | PB6 (I2C1) |
| SDA | PB7 (I2C1) |
| AD0 | GND (adres 0x68) |
| VCC / GND | 3.3 V / GND |

- Sonuçlar `mpu` değişkeninde: ivme (g), açısal hız (derece/s), sıcaklık, `Angle_X` (roll), `Angle_Y` (pitch).
- Ölçek ve filtre `main.c` içindeki `MPU6050_Init` satırından değişir.
- Yaw açısı yok, onun için manyetometre gerekiyor.

## English

Reads the MPU-6050 accelerometer and gyroscope over I2C. A complementary filter combines both into roll
and pitch angles. The wiring table above applies.

- Results are in the `mpu` variable: acceleration (g), angular rate (deg/s), temperature, `Angle_X` (roll)
  and `Angle_Y` (pitch).
- Change the ranges and the filter in the `MPU6050_Init` line in `main.c`.
- There is no yaw angle, that would need a magnetometer.
