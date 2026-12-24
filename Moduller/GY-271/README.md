# GY-271 (QMC5883L)

**Türkçe** · [English](#english)

QMC5883L manyetik alan sensörünün (pusula) I2C ile okunması. Üç eksen mikrotesla olarak hesaplanıyor.

| Modül | STM32F407VG |
|---|---|
| SCL | PB6 (I2C1) |
| SDA | PB7 (I2C1) |
| VCC / GND | 3.3 V / GND |

- Sonuçlar `qmc` değişkeninde: `Mx`, `My`, `Mz` ve `Magnitude`.
- **Kalibrasyon:** `main.c` içindeki `MAG_BIAS` değerleri benim modülümün. Kendi modülünüz için
  `CALIBRATE_MAG` 1 yapın, 20 saniye boyunca modülü her yöne çevirin ve çıkan `qmc.bias` ile `qmc.scale`
  değerlerini oraya yazın.
- GY-271 kartlarının bir kısmında HMC5883L var, bu kod onunla çalışmaz (`QMC_ERR_I2C` döner).

## English

Reads the QMC5883L magnetometer (compass) over I2C. The three axes are given in microtesla. The wiring
table above applies.

- Results are in the `qmc` variable: `Mx`, `My`, `Mz` and `Magnitude`.
- **Calibration:** the `MAG_BIAS` values in `main.c` belong to my module. For yours, set `CALIBRATE_MAG`
  to 1, turn the module in every direction for 20 seconds and copy `qmc.bias` and `qmc.scale` there.
- Some GY-271 boards carry an HMC5883L instead. This code does not work with it (returns `QMC_ERR_I2C`).
