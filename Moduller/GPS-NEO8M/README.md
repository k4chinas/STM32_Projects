# GPS-NEO8M

**Türkçe** · [English](#english)

u-blox NEO-8M GPS modülünün UART ve DMA ile okunması. NMEA satırlarından konum, hız, yükseklik, saat ve
uydu bilgisi çözülüyor.

| Modül | STM32F407VG |
|---|---|
| RX | PB10 (USART3_TX) |
| TX | PB11 (USART3_RX) |
| VCC / GND | 3.3 V / GND |

- Açılışta modül 115200 baud ve 10 Hz'e ayarlanıyor (`main.c` içinde `GPS_Configration_Full`).
- Sonuçlar `gps` değişkeninde. CubeIDE'de *Live Expressions* ile bakılabilir.
- Kart 8 MHz kristal kullanıyor. İlk konum için modülün gökyüzünü görmesi gerekiyor.

## English

Reads a u-blox NEO-8M GPS module over UART with DMA. Position, speed, altitude, time and satellite
info are parsed from the NMEA sentences. The wiring table above applies.

- At start-up the module is set to 115200 baud and 10 Hz (`GPS_Configration_Full` in `main.c`).
- Results are in the `gps` variable, you can watch it with *Live Expressions* in CubeIDE.
- The board uses an 8 MHz crystal. The module needs a view of the sky for its first fix.
