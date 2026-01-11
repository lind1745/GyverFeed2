#include "microDS1302.h"

static uint8_t _ds_DIM(uint8_t i) {
    return (i < 7) ? ((i == 1) ? 28 : ((i & 1) ? 30 : 31)) : ((i & 1) ? 31 : 30);
}

static uint16_t getWeekDay(uint16_t y, uint8_t m, uint8_t d) {
    if (y >= 2000) y -= 2000;
    uint16_t days = d;
    for (uint8_t i = 1; i < m; ++i) days += _ds_DIM(i - 1);
    if (m > 2 && y % 4 == 0) ++days;
    return (days + 365 * y + (y + 3) / 4 + 4) % 7 + 1;
}

MicroDS1302::MicroDS1302(uint8_t cePin, uint8_t ioPin, uint8_t sclkPin)
    : _ce(cePin), _io(ioPin), _sclk(sclkPin) {
    pinMode(_ce, OUTPUT);
    pinMode(_io, OUTPUT);
    pinMode(_sclk, OUTPUT);

    digitalWrite(_ce, LOW);
    digitalWrite(_sclk, LOW);
}

bool MicroDS1302::begin() {
    return true; // DS1302 не отвечает, просто считаем что он есть
}

void MicroDS1302::writeByte(uint8_t value) {
    pinMode(_io, OUTPUT);
    for (uint8_t i = 0; i < 8; i++) {
        digitalWrite(_io, value & 0x01);
        digitalWrite(_sclk, HIGH);
        digitalWrite(_sclk, LOW);
        value >>= 1;
    }
}

uint8_t MicroDS1302::readByte() {
    uint8_t value = 0;
    pinMode(_io, INPUT);

    for (uint8_t i = 0; i < 8; i++) {
        value >>= 1;
        if (digitalRead(_io)) value |= 0x80;
        digitalWrite(_sclk, HIGH);
        digitalWrite(_sclk, LOW);
    }
    return value;
}

void MicroDS1302::writeRegister(uint8_t reg, uint8_t value) {
    digitalWrite(_ce, HIGH);
    writeByte(0x80 | (reg << 1));
    writeByte(value);
    digitalWrite(_ce, LOW);
}

uint8_t MicroDS1302::readRegister(uint8_t reg) {
    digitalWrite(_ce, HIGH);
    writeByte(0x81 | (reg << 1));
    uint8_t v = readByte();
    digitalWrite(_ce, LOW);
    return v;
}

uint8_t MicroDS1302::encodeRegister(int8_t data) {
    return (((data / 10) << 4) | (data % 10));
}

uint8_t MicroDS1302::unpackRegister(uint8_t data) {
    return ((data >> 4) * 10 + (data & 0xF));
}

void MicroDS1302::setTime(int8_t seconds, int8_t minutes, int8_t hours,
                          int8_t date, int8_t month, int16_t year) {

    month = constrain(month, 1, 12);
    date = constrain(date, 1, _ds_DIM(month - 1));
    seconds = constrain(seconds, 0, 59);
    minutes = constrain(minutes, 0, 59);
    hours = constrain(hours, 0, 23);

    uint8_t day = getWeekDay(year, month, date);
    year -= 2000;

    writeRegister(0, encodeRegister(seconds));
    writeRegister(1, encodeRegister(minutes));
    writeRegister(2, encodeRegister(hours));
    writeRegister(3, encodeRegister(date));
    writeRegister(4, encodeRegister(month));
    writeRegister(5, day);
    writeRegister(6, encodeRegister(year));
}

void MicroDS1302::setHMSDMY(int8_t hours, int8_t minutes, int8_t seconds,
                            int8_t date, int8_t month, int16_t year) {
    setTime(seconds, minutes, hours, date, month, year);
}

void MicroDS1302::setTime(DateTime t) {
    setTime(t.second, t.minute, t.hour, t.date, t.month, t.year);
}

static int charToDec(const char* p) {
    return (10 * (*p - '0') + (*++p - '0'));
}

void MicroDS1302::setTime(const __FlashStringHelper* stamp) {
    char buff[25];
    memcpy_P(buff, stamp, 25);

    int h, m, s, d, mo, y;
    h = charToDec(buff + 11);
    m = charToDec(buff + 14);
    s = charToDec(buff + 17);
    d = charToDec(buff + 8);

    switch (buff[4]) {
        case 'J': mo = (buff[5] == 'a') ? 1 : ((buff[6] == 'n') ? 6 : 7); break;
        case 'F': mo = 2; break;
        case 'A': mo = (buff[6] == 'r') ? 4 : 8; break;
        case 'M': mo = (buff[6] == 'r') ? 3 : 5; break;
        case 'S': mo = 9; break;
        case 'O': mo = 10; break;
        case 'N': mo = 11; break;
        case 'D': mo = 12; break;
    }

    y = 2000 + charToDec(buff + 22);
    setTime(s, m, h, d, mo, y);
}

DateTime MicroDS1302::getTime() {
    DateTime now;
    now.second = unpackRegister(readRegister(0));
    now.minute = unpackRegister(readRegister(1));
    now.hour   = unpackRegister(readRegister(2));
    now.date   = unpackRegister(readRegister(3));
    now.month  = unpackRegister(readRegister(4));
    now.day    = readRegister(5);
    now.year   = unpackRegister(readRegister(6)) + 2000;
    return now;
}

uint8_t MicroDS1302::getSeconds() { return unpackRegister(readRegister(0)); }
uint8_t MicroDS1302::getMinutes() { return unpackRegister(readRegister(1)); }
uint8_t MicroDS1302::getHours()   { return unpackRegister(readRegister(2)); }
uint8_t MicroDS1302::getDay()     { return readRegister(5); }
uint8_t MicroDS1302::getDate()    { return unpackRegister(readRegister(3)); }
uint8_t MicroDS1302::getMonth()   { return unpackRegister(readRegister(4)); }
uint16_t MicroDS1302::getYear()   { return unpackRegister(readRegister(6)) + 2000; }

String MicroDS1302::getTimeString() {
    DateTime n = getTime();
    char buf[9];
    sprintf(buf, "%02u:%02u:%02u", n.hour, n.minute, n.second);
    return String(buf);
}

String MicroDS1302::getDateString() {
    DateTime n = getTime();
    char buf[11];
    sprintf(buf, "%02u.%02u.%04u", n.date, n.month, n.year);
    return String(buf);
}

void MicroDS1302::getTimeChar(char* a) {
    DateTime n = getTime();
    sprintf(a, "%02u:%02u:%02u", n.hour, n.minute, n.second);
}

void MicroDS1302::getDateChar(char* a) {
    DateTime n = getTime();
    sprintf(a, "%02u.%02u.%04u", n.date, n.month, n.year);
}

bool MicroDS1302::lostPower() {
    return (getYear() == 2000 && getMonth() == 1 && getDate() == 1);
}
