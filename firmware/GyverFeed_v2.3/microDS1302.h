#ifndef microDS1302_h
#define microDS1302_h

#include <Arduino.h>

struct DateTime {
    uint8_t second;
    uint8_t minute;
    uint8_t hour;
    uint8_t day;
    uint8_t date;
    uint8_t month;
    uint16_t year;
};

class MicroDS1302 {
public:
    MicroDS1302(uint8_t cePin, uint8_t ioPin, uint8_t sclkPin);

    bool begin();

    void setTime(const __FlashStringHelper* stamp);
    void setTime(DateTime time);
    void setTime(int8_t seconds, int8_t minutes, int8_t hours,
                 int8_t date, int8_t month, int16_t year);
    void setHMSDMY(int8_t hours, int8_t minutes, int8_t seconds,
                   int8_t date, int8_t month, int16_t year);

    DateTime getTime();
    uint8_t getSeconds();
    uint8_t getMinutes();
    uint8_t getHours();
    uint8_t getDay();
    uint8_t getDate();
    uint8_t getMonth();
    uint16_t getYear();

    String getTimeString();
    String getDateString();
    void getTimeChar(char* array);
    void getDateChar(char* array);

    bool lostPower(); // DS1302 не имеет флага, но проверим 01.01.2000

private:
    uint8_t _ce, _io, _sclk;

    void writeByte(uint8_t value);
    uint8_t readByte();
    void writeRegister(uint8_t reg, uint8_t value);
    uint8_t readRegister(uint8_t reg);

    uint8_t encodeRegister(int8_t data);
    uint8_t unpackRegister(uint8_t data);
};

#endif
