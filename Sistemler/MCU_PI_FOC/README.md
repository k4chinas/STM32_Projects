# MCU_PI_FOC

**Türkçe** · [English](#english)

Hall sensörlü BLDC motor için FOC (alan yönlendirmeli kontrol) ve adaptif hız PI. RTOS yok, kontrol ADC
kesmesinde çalışıyor.

| Bağlantı | STM32F446RE |
|---|---|
| Üst / high side A, B, C | PC6, PC8, PA9 |
| Alt / low side A, B, C | PC7, PA8, PA10 |
| Hall A, B, C | PB6, PB7, PB8 |
| Akım / current A, B, C | PA4, PA5, PA6 |
| Besleme gerilimi / supply voltage | PA1 |
| Pot | PB1 |
| Enable, yön / direction | PC12, PB13 |

- Akım PI ve SVPWM 10 kHz'de, hız PI 100 Hz'de çalışıyor. PWM'ler arasında 1 us ölü zaman var.
- Pot hız referansı veriyor. Hata büyükken kazanç yüksek, referansa yaklaşınca düşüyor (adaptif PI).

**Dikkat:** İlk denemeyi motor boştayken, düşük gerilimle ve akım sınırlı kaynakla yapın.

- `FOC.h` içindeki `POLE_PAIRS`, `MOTOR_R`, `MOTOR_L`, `MOTOR_KE` ve `HALL_OFFSET` motora göre değişmeli.
- `Speed_PI.h` içindeki `MOTOR_J` ve `MOTOR_B` örnek değer, kendi motorunuzla değiştirin.
- 40 A'in üstünde (`CURRENT_MAX`) ve 20 V'un altında (`VDC_MIN`) sistem kapanıyor.

## English

FOC (field oriented control) with an adaptive speed PI for a BLDC motor with hall sensors. No RTOS, the
control runs in the ADC interrupt. The connection table above applies.

- Current PI and SVPWM run at 10 kHz, the speed PI at 100 Hz. The PWMs have 1 us dead time.
- The pot sets the speed reference. The gain is high while the error is large and drops near the reference
  (adaptive PI).

**Careful:** do the first run without load, at low voltage and with a current-limited supply.

- `POLE_PAIRS`, `MOTOR_R`, `MOTOR_L`, `MOTOR_KE` and `HALL_OFFSET` in `FOC.h` depend on the motor.
- `MOTOR_J` and `MOTOR_B` in `Speed_PI.h` are example values, replace them with yours.
- The system shuts down above 40 A (`CURRENT_MAX`) and below 20 V (`VDC_MIN`).
