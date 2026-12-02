//reconstrução da biblioteca original da STM
//Porque este arquivo existe? o Mbed OS entra em race condition com a arduino core, por isso reconstruí
//Facilitar a vida do programador futuro, não edite este arquivo em hipótese alguma
#include <Arduino.h>
#include <mbed_mktime.h>
#include <time.h>

class STM32RTC {
public:
    enum Source_Clock {
        LSI_CLOCK,
        LSE_CLOCK,
        HSE_CLOCK
    };

    enum Hour_Format {
        HOUR_12,
        HOUR_24
    };

private:
    STM32RTC() {
        // Garante que o RTC comece em uma data valida (01/01/2000) caso esteja zerado
        if (time(NULL) < 946684800) {
            struct tm t = {0};
            t.tm_year = 100; // 2000
            t.tm_mon  = 0;   // Janeiro
            t.tm_mday = 1;   // Dia 1
            save_tm(t);
        }
    }

    struct tm now_tm() {
        time_t now = time(NULL);
        struct tm* ptr = localtime(&now);
        if (ptr != NULL) {
            return *ptr;
        }
        struct tm fallback = {0};
        fallback.tm_year = 100;
        fallback.tm_mday = 1;
        return fallback;
    }

    void save_tm(struct tm& t) {
        t.tm_isdst = -1; // Deixa o sistema calcular horario de verao/padrao sem deslocar horas
        time_t timestamp = mktime(&t);
        if (timestamp != (time_t)-1) {
            set_time(timestamp);
        }
    }

public:
    // Impede copias da instancia Singleton
    STM32RTC(const STM32RTC&) = delete;
    void operator=(const STM32RTC&) = delete;

    static STM32RTC& getInstance() {
        static STM32RTC instance;
        return instance;
    }

    // Metodos de inicializacao compatíveis com STM32RTC
    void begin(bool resetTime = false, Hour_Format format = HOUR_24) {
        (void)format;
        if (resetTime) {
            struct tm t = {0};
            t.tm_year = 100;
            t.tm_mon  = 0;
            t.tm_mday = 1;
            save_tm(t);
        }
    }

    void setClockSource(Source_Clock source) {
        (void)source; // O Mbed OS do Opta ja gerencia o oscilador automaticamente
    }

    // Getters (retornam no exato formato da STM32RTC: ano 00-99, mes 1-12, dia 1-31)
    uint8_t getDay()     { return (uint8_t)now_tm().tm_mday; }
    uint8_t getMonth()   { return (uint8_t)(now_tm().tm_mon + 1); }
    uint8_t getYear()    { return (uint8_t)(now_tm().tm_year - 100); }
    uint8_t getWeekDay() { return (uint8_t)(now_tm().tm_wday == 0 ? 7 : now_tm().tm_wday); }
    uint8_t getHours()   { return (uint8_t)now_tm().tm_hour; }
    uint8_t getMinutes() { return (uint8_t)now_tm().tm_min; }
    uint8_t getSeconds() { return (uint8_t)now_tm().tm_sec; }

    // Setters individuais
    void setDay(uint8_t day) {
        struct tm t = now_tm();
        t.tm_mday = day;
        save_tm(t);
    }

    void setMonth(uint8_t month) {
        struct tm t = now_tm();
        t.tm_mon = (month > 0) ? (month - 1) : 0;
        save_tm(t);
    }

    void setYear(uint8_t year) {
        struct tm t = now_tm();
        // Aceita tanto 26 quanto 2026 caso voce passe o ano cheio
        t.tm_year = (year >= 100) ? (year - 1900) : (year + 100);
        save_tm(t);
    }

    void setWeekDay(uint8_t weekDay) {
        struct tm t = now_tm();
        t.tm_wday = (weekDay == 7) ? 0 : weekDay;
        save_tm(t);
    }

    void setHours(uint8_t hours) {
        struct tm t = now_tm();
        t.tm_hour = hours;
        save_tm(t);
    }

    void setMinutes(uint8_t minutes) {
        struct tm t = now_tm();
        t.tm_min = minutes;
        save_tm(t);
    }

    void setSeconds(uint8_t seconds) {
        struct tm t = now_tm();
        t.tm_sec = seconds;
        save_tm(t);
    }

    // Setters em bloco (caso voce use setDate ou setTime em alguma parte do codigo)
    void setTime(uint8_t hours, uint8_t minutes, uint8_t seconds) {
        struct tm t = now_tm();
        t.tm_hour = hours;
        t.tm_min  = minutes;
        t.tm_sec  = seconds;
        save_tm(t);
    }

    void setDate(uint8_t day, uint8_t month, uint8_t year) {
        struct tm t = now_tm();
        t.tm_mday = day;
        t.tm_mon  = (month > 0) ? (month - 1) : 0;
        t.tm_year = (year >= 100) ? (year - 1900) : (year + 100);
        save_tm(t);
    }

    void setDate(uint8_t weekDay, uint8_t day, uint8_t month, uint8_t year) {
        (void)weekDay;
        setDate(day, month, year);
    }

    // Compatibilidade com Epoch Unix (util para NTP)
    uint32_t getEpoch() {
        return (uint32_t)time(NULL);
    }

    void setEpoch(uint32_t epoch) {
        set_time((time_t)epoch);
    }
};
