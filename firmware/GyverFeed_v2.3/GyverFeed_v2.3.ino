/*
  Скетч к проекту "Автокормушка 2"
  Адаптирован под DS1302 / DS3231 через config.h
*/

const byte feedTime[][2] = {
  {7, 0},       // часы, минуты. НЕ НАЧИНАТЬ ЧИСЛО С НУЛЯ
  {11, 00},
  {15, 00},
  {17, 00},
  {17, 10},
};

#define EE_RESET 12         // любое число 0-255. Измени, чтобы сбросить настройки и обновить время
#define FEED_SPEED 3000     // задержка между шагами мотора (мкс)
#define BTN_PIN 2           // кнопка
#define STEPS_FRW 19        // шаги вперёд
#define STEPS_BKW 12        // шаги назад
const byte drvPins[] = {3, 4, 5, 6};  // драйвер (фазаА1, фазаА2, фазаВ1, фазаВ2)

// =========================================================
#include <EEPROM.h>
#include "buildTime.h"
#include "config.h"

#include "EncButton.h"
EncButton<EB_TICK, BTN_PIN> btn;

// ================= RTC ВЫБОР ЧЕРЕЗ config.h =================

#ifdef RTC_DS3231
#include "microDS3231.h"
MicroDS3231 rtc;
#endif

#ifdef RTC_DS1302
#include "microDS1302.h"
MicroDS1302 rtc(DS1302_PIN_CE, DS1302_PIN_IO, DS1302_PIN_SCLK);
#endif

// =========================================================

int feedAmount = 100;

void setup() {
  rtc.begin();

  if (EEPROM.read(0) != EE_RESET) {   // первый запуск
    EEPROM.write(0, EE_RESET);
    EEPROM.put(1, feedAmount);

    // Установка времени компиляции
    rtc.setTime(
      BUILD_SEC,
      BUILD_MIN,
      BUILD_HOUR,
      BUILD_DAY,
      BUILD_MONTH,
      BUILD_YEAR
    );
  }

  EEPROM.get(1, feedAmount);

  for (byte i = 0; i < 4; i++) pinMode(drvPins[i], OUTPUT);   // пины выходы
}

void loop() {
  static uint32_t tmr = 0;
  if (millis() - tmr > 500) {           // два раза в секунду
    static byte prevMin = 0;
    tmr = millis();

    DateTime now = rtc.getTime();

    if (prevMin != now.minute) {
      prevMin = now.minute;

      for (byte i = 0; i < sizeof(feedTime) / 2; i++)
        if (feedTime[i][0] == now.hour && feedTime[i][1] == now.minute)
          feed();
    }
  }

  btn.tick();
  if (btn.click()) feed();

  if (btn.hold()) {
    int newAmount = 0;

    while (btn.isHold()) {
      btn.tick();
      oneRev();
      newAmount++;
    }

    disableMotor();
    feedAmount = newAmount;
    EEPROM.put(1, feedAmount);
  }
}

void feed() {
  for (int i = 0; i < feedAmount; i++) oneRev();
  disableMotor();
}

// выключаем ток на мотор
void disableMotor() {
  for (byte i = 0; i < 4; i++) digitalWrite(drvPins[i], 0);
}

void oneRev() {
  for (int i = 0; i < STEPS_BKW; i++) runMotor(-1);
  for (int i = 0; i < STEPS_FRW; i++) runMotor(1);
}

const byte steps[] = {0b1010, 0b0110, 0b0101, 0b1001};
void runMotor(int8_t dir) {
  static byte step = 0;
  for (byte i = 0; i < 4; i++)
    digitalWrite(drvPins[i], bitRead(steps[step & 0b11], i));

  delayMicroseconds(FEED_SPEED);
  step += dir;
}
