# MCU_RTOS

**Türkçe** · [English](#english)

Hall sensörlü BLDC motor sürücü. Six-step komütasyon, FreeRTOS ile üç task.

| Bağlantı | STM32F446RE |
|---|---|
| Üst / high side A, B, C | PC6, PC8, PA9 |
| Alt / low side A, B, C | PC7, PA8, PA10 |
| Hall A, B, C | PB6, PB7, PB8 |
| Akım / current A, B, C | PA4, PA5, PA6 |
| Besleme gerilimi / supply voltage | PA1 |
| Pot | PB1 |
| Enable, yön / direction | PC12, PB13 |
| UART4 (115200) | PC10 / PC11 |

| Task | Görevi | What it does |
|---|---|---|
| `motorTask` | 1 ms'de bir pot, yön, enable ve korumalar | Pot, direction, enable and protections every 1 ms |
| `hizTask` | 10 ms'de bir hız hesabı, istenirse hız PI | Speed calculation every 10 ms, optional speed PI |
| `haberTask` | Durumu UART4'e yazar | Writes the status to UART4 |

Hall değişince motorun adımı kesmede atılıyor, task'ları beklemiyor.

**Dikkat:** İlk denemeyi motor boştayken, düşük gerilimle ve akım sınırlı kaynakla yapın.

- `Motor_Control.h`: kutup sayısı, teker çapı, akım sınırı (`CURRENT_LIMIT` 30 A, `CURRENT_MAX` 60 A) ve
  kalkış rampası (`DUTY_RAMP`). Kendi motorunuza göre değiştirin.
- Varsayılan olarak pot doğrudan duty veriyor. Hız kontrolü için `Speed_PI.h` içinde `HIZ_KONTROL` 1
  yapılır, önce aynı dosyadaki motor değerleri değiştirilmeli.
- Motor titreyip dönmüyorsa hall tablosu o motora uymuyordur, `Motor_Control.c` içinden düzeltilir.

## English

BLDC motor driver with hall sensors. Six-step commutation and three FreeRTOS tasks. The connection and
task tables above apply. The commutation step is done in the hall interrupt, it does not wait for a task.

**Careful:** do the first run without load, at low voltage and with a current-limited supply.

- `Motor_Control.h`: pole pairs, wheel diameter, current limits (`CURRENT_LIMIT` 30 A, `CURRENT_MAX` 60 A)
  and the start ramp (`DUTY_RAMP`). Change them for your motor.
- By default the pot sets the duty directly. For speed control set `HIZ_KONTROL` to 1 in `Speed_PI.h`,
  after replacing the motor values in the same file.
- If the motor shakes instead of turning, the hall table does not match your motor. Fix it in
  `Motor_Control.c`.
