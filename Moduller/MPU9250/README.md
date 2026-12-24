# MPU9250

**Türkçe** · [English](#english)

MPU9250'nin ivme, jiroskop ve sıcaklık ölçümlerinin I2C ile okunması. İstenirse SPI da kullanılabilir.

| Modül | STM32F407VG |
|---|---|
| SCL | PB6 (I2C1) |
| SDA | PB7 (I2C1) |
| AD0 | GND (adres 0x68) |
| VCC / GND | 3.3 V / GND |

- Açılışta jiroskopun ofseti ölçülüyor, bu sırada kart birkaç saniye kıpırdamadan durmalı.
- **Kalibrasyon:** `main.c` içindeki `ACC_MIN_G` ve `ACC_MAX_G` benim modülümün 6 nokta ölçümleri. Kendi
  modülünüz için `MPU9250_CalibrateAccelAxis` ile ölçüp değiştirin.
- Sonuçlar `mpu` değişkeninde: `accel_p`, `gyro_p` ve `Temprature`.
- SPI için `MPU9250.h` içindeki `MPU9250_USE_SPI` satırını açın, CubeMX'te de SPI1'i ekleyin.

## English

Reads acceleration, angular rate and temperature from the MPU9250 over I2C. SPI is also possible. The
wiring table above applies.

- The gyro offset is measured at start-up, keep the board still for a few seconds.
- **Calibration:** `ACC_MIN_G` and `ACC_MAX_G` in `main.c` are the 6-point values of my module. Measure
  yours with `MPU9250_CalibrateAccelAxis` and replace them.
- Results are in the `mpu` variable: `accel_p`, `gyro_p` and `Temprature`.
- For SPI, enable the `MPU9250_USE_SPI` line in `MPU9250.h` and add SPI1 in CubeMX.
