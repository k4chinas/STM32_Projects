# GY-63 (MS5611)

**Türkçe** · [English](#english)

MS5611 basınç sensörünün SPI ile okunması. Sıcaklık, basınç ve yükseklik hesaplanıyor.

| Modül | STM32F407VG |
|---|---|
| SCL | PA5 (SPI1_SCK) |
| SDA | PA7 (SPI1_MOSI) |
| SDO | PA6 (SPI1_MISO) |
| CSB | PA4 |
| PS | GND (SPI seçimi) |
| VCC / GND | 3.3 V / GND |

- Sensörün içindeki kalibrasyon değerleri CRC ile kontrol ediliyor, hata varsa `gyStatus` gösteriyor.
- Sonuçlar `GY` değişkeninde.
- İşlemci dahili osilatörle (HSI) çalışıyor, kristal gerekmiyor.

## English

Reads the MS5611 pressure sensor over SPI and calculates temperature, pressure and altitude. The wiring
table above applies, PS must be tied to GND to select SPI.

- The factory calibration values in the sensor are checked with their CRC, `gyStatus` shows errors.
- Results are in the `GY` variable.
- The MCU runs from its internal oscillator (HSI), no crystal needed.
