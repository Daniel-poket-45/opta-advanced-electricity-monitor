//reconstrução da biblioteca original da STM
//Porque este arquivo existe? o Mbed OS entra em race condition com a arduino core, por isso reconstruí
//Facilitar a vida do programador futuro, não edite este arquivo em hipótese alguma
// RTC do Arduino Opta (Mbed OS) com a mesma interface da STM32RTC.
// Mantém a hora sem fuso: o que for gravado é o que será lido.
#pragma once
#include <Arduino.h>
#include <mbed.h>
#include <cstdint>
#include <time.h>

class STM32RTC {
public:
    enum Source_Clock { LSI_CLOCK, LSE_CLOCK, HSE_CLOCK };
    enum Hour_Format  { HOUR_12, HOUR_24 };

    STM32RTC(const STM32RTC&) = delete;
    void operator=(const STM32RTC&) = delete;

    static STM32RTC& getInstance() {
        static STM32RTC instance;
        return instance;
    }

    // Opcionais: o relógio já funciona sem chamar nenhum dos dois
    void begin(bool resetTime = false, Hour_Format = HOUR_24) { // somente 24h
        if (resetTime) setEpoch(INICIO_2000);
    }
    void setClockSource(Source_Clock) {} // o Mbed já cuida do oscilador

    // Data e hora completas em uma única leitura
    struct tm now() {
        time_t ts = time(NULL);
        struct tm t = {};
        localtime_r(&ts, &t); // não usa buffer compartilhado
        return t;
    }

    // Ano 0-99, mês 1-12, dia da semana 1 (segunda) a 7 (domingo)
    uint8_t getDay()     { return now().tm_mday; }
    uint8_t getMonth()   { return now().tm_mon + 1; }
    uint8_t getYear()    { return now().tm_year - 100; }
    uint8_t getWeekDay() { int w = now().tm_wday; return w == 0 ? 7 : w; }
    uint8_t getHours()   { return now().tm_hour; }
    uint8_t getMinutes() { return now().tm_min; }
    uint8_t getSeconds() { return now().tm_sec; }

    // Setters retornam false e não mexem no relógio se a data não existir
    bool setYear(uint16_t v)   { return setField(0, v); } // 26 ou 2026
    bool setMonth(uint8_t v)   { return setField(1, v); }
    bool setDay(uint8_t v)     { return setField(2, v); }
    bool setHours(uint8_t v)   { return setField(3, v); }
    bool setMinutes(uint8_t v) { return setField(4, v); }
    bool setSeconds(uint8_t v) { return setField(5, v); }
    void setWeekDay(uint8_t)   {} // calculado a partir da data

    bool setTime(uint8_t h, uint8_t m, uint8_t s) {
        _mutex.lock();
        struct tm t = now();
        bool ok = write(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, h, m, s);
        _mutex.unlock();
        return ok;
    }

    bool setDate(uint8_t day, uint8_t month, uint16_t year) {
        _mutex.lock();
        struct tm t = now();
        bool ok = write(year, month, day, t.tm_hour, t.tm_min, t.tm_sec);
        _mutex.unlock();
        return ok;
    }
    bool setDate(uint8_t /*weekDay*/, uint8_t day, uint8_t month, uint16_t year) {
        return setDate(day, month, year);
    }

    uint32_t getEpoch() { return (uint32_t)time(NULL); }
    void setEpoch(uint32_t epoch) {
        _mutex.lock();
        set_time((time_t)epoch);
        _mutex.unlock();
    }

private:
    static const uint32_t INICIO_2000 = 946684800UL; // 01/01/2000 00:00:00
    rtos::Mutex _mutex;

    // Relógio zerado (primeira vez ou muito tempo sem energia): vai para 2000
    STM32RTC() {
        if (time(NULL) < (time_t)INICIO_2000) set_time(INICIO_2000);
    }

    bool setField(int field, int value) {
        _mutex.lock();
        struct tm t = now();
        int v[6] = { t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                     t.tm_hour, t.tm_min, t.tm_sec };
        v[field] = value;
        bool ok = write(v[0], v[1], v[2], v[3], v[4], v[5]);
        _mutex.unlock();
        return ok;
    }

    static bool write(int year, int month, int day, int h, int m, int s) {
        static const uint8_t dias[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        if (year >= 0 && year < 100) year += 2000;
        // 2037: limite seguro caso time_t tenha 32 bits
        if (year < 2000 || year > 2037 || month < 1 || month > 12) return false;
        int maxDay = dias[month - 1] + (month == 2 && year % 4 == 0 ? 1 : 0);
        if (day < 1 || day > maxDay) return false;
        if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) return false;

        struct tm t = {};
        t.tm_year = year - 1900;
        t.tm_mon  = month - 1;
        t.tm_mday = day;
        t.tm_hour = h;
        t.tm_min  = m;
        t.tm_sec  = s;
        time_t ts = mktime(&t);
        if (ts == (time_t)-1) return false;
        set_time(ts);
        return true;
    }
};
