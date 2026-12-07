#include <STM32RTC.h>
#include <cstdint.h>
#include <string.h>
#include <Ethernet.h>
#include <BlockDevice.h>
#include <MBRBlockDevice.h>
#include <LittleFileSystem.h>
#include <cmath>

namespace scheduler{
  
    /**
    * @brief Instaciador de controlador de contexto de tarefas
    * @details ao você instanciar isso, por favor se atente a não utilizar para duas tarefas, é uma instância para cada tarefa, por favo respeite isso
    */
    class LogicalTimedThread{
    private:
        unsigned long last_time;
        unsigned long interval;

    public:
        /**
        * @brief Construtor, só pede o intervalo que a tarefa será executada
        * @details A cada chamada da função ready() é feito o cálculo automático de defirença de tempo, atente-se ao travamento da placa pois pode atrapalha ro tempo de execussão
        * @param[in] É o tempo de intervalo da atual tarefa que você vai executar continuamente
        */
        LogicalTimedThread(unsigned long interval){
            this->last_time = millis();
            this->interval = interval;
        }

        /**
        * @brief Essa função só serve pra retornar o tempo atual :)
        */
        unsigned long get_current_time(){
            return millis();
        }

        /**
        * @brief Essa função só serve pra retornar o último tempo calculado
        */
        unsigned long get_last_time(){
            return last_time;
        }

        /**
        * @brief Verifica se o intervalo de tempo entre execussão da tarefa dito no construtor foi atingido
        * @details se for atingido retorna ture se não false, ela também atualiza a variável de private: mlast_time
        * @return bool
        */
        bool ready(){
            unsigned long now = millis();

            if(now - last_time >= interval){
                last_time = now;
                return true;
            }
            return false;
        }
    };
}

namespace chronos{
    const uint8_t JAN = 1;
    const uint8_t FEV = 2;
    const uint8_t MAR = 3;
    const uint8_t APR = 4;
    const uint8_t MAY = 5;
    const uint8_t JUN = 6;
    const uint8_t JUL = 7;
    const uint8_t AUG = 8;
    const uint8_t SEP = 9;
    const uint8_t OCT = 10;
    const uint8_t NOV = 11;
    const uint8_t DEC = 12;

    /**
    * @brief Implementação personalizada com RTC e NTP da std::chronos
    * @details Gerencia completamente data e hora e o componente RTC, deve ser instanciada somente UMA ÚNICA VEZ
    */
    class Date{
    private:
        STM32RTC& rtc = STM32RTC::getInstance();
    public:
        Date(uint8_t _hour, uint8_t _minute, uint8_t _second, uint16_t _year, uint8_t _day, uint8_t _month){
            set_year(_year);
            set_day(_day);
            set_month(_month);
            set_hour(_hour);
            set_minute(_minute);
            set_second(_second);
        }
        
        bool set_day(uint8_t day){
            //lógica de verificação de fevereiro (caso bissexto segundo STD::CHRONO)
            if(rtc.getMonth() == FEV){
                if((rtc.getYear() % 4 == 0 && rtc.getYear() % 100 != 0) || (rtc.getYear() % 400 == 0)){
                    if(day > 0 && day <= 29){
                        rtc.setDay(day);  
                        log::print("Day changed to: ", rtc.getDay(), log::LOG_LEVEL::WARNING);
                        return true;
                    }else{
                        log::print("Day not changed! The day must be greater than zero and less than 29 for February in leap years - INCORRECT DAY: ", day, log::LOG_LEVEL::ERROR);
                        return false;
                    }
                }else{ //caso não for bissexto
                    if(day > 0 && day <= 28){
                        rtc.setDay(day);    
                        log::print("Day changed to: ", rtc.getDay(), log::LOG_LEVEL::WARNING);
                        return true;
                    }else{
                        log::print("Day not changed! The day must be greater than zero and less than 28 in February - INCORRECT DAY: ", day, log::LOG_LEVEL::ERROR);
                        return false;
                    }
                }
                
            //lógica de verificação de 31 dias
            }else if(rtc.getMonth() == JAN || rtc.getMonth() == MAR || rtc.getMonth() == MAY || rtc.getMonth() == JUL || rtc.getMonth() == AUG || rtc.getMonth() == OCT || rtc.getMonth() == DEC){
                if(day > 0 && day <=31){
                    rtc.setDay(day);
                    log::print("Day changed to: ", rtc.getDay(), log::LOG_LEVEL::WARNING);
                    return true;
                }else{
                    log::print("Day not changed! The day must be greater than zero and less than 31 for the months of January, March, May, July, August, October, and December. - INCORRECT DAY: ", day, log::LOG_LEVEL::ERROR);
                    return false;
                }
                
            //lógica de verificação de 30 dias
            }else if(rtc.getMonth() == APR || rtc.getMonth() == JUN || rtc.getMonth() == SEP || rtc.getMonth() == NOV){
                if(day > 0 && day <= 30){
                    rtc.setDay(day);
                    log::print("Day changed to: ", rtc.getDay(), log::LOG_LEVEL::WARNING);
                    return true;
                }else{
                    log::print("Day not changed! The day must be greater than zero and less than 31 for the months of April, June, September, and November. - INCORRECT DAY: ", day, log::LOG_LEVEL::ERROR);
                return false;
                }
                
            //caso digitou um número inválido
            }else{
                rtc.setDay(1);
                log::print("Set day failed, fallbacking to day 1... - INCORRECT DAY: ", day, log::LOG_LEVEL::ERROR);
                return false;
            }
        }

        bool set_month(uint8_t month){
        if(month > 0 && month <= 12){

            //se for fevereiro o mês a ser setado
            if(month == FEV){
                //se for ano bissexto
                if(((rtc.getYear() + 2000) % 4 == 0 && (rtc.getYear() + 2000) % 100 != 0) || ((rtc.getYear() + 2000) % 400 == 0)){
                    if(rtc.getDay() > 29){
                        rtc.setDay(29);
                        log::print("Set month incongruence, fallbacking to day 29... - Month changed to: ", month, log::LOG_LEVEL::WARNING);
                    }else{
                        log::print("Month changed to: ", month, log::LOG_LEVEL::WARNING);
                    }

                    rtc.setMonth(month);
                    return true;

                }else{ //se não for ano bissexto
                    if(rtc.getDay() > 28){
                        rtc.setDay(28);
                        log::print("Set month incongruence, fallbacking to day 28... - Month changed to: ", month, log::LOG_LEVEL::WARNING);
                    }else{
                        log::print("Month changed to: ", month, log::LOG_LEVEL::WARNING);
                    }

                    rtc.setMonth(month);
                    return true;
                }
            }

            //lógica dos meses com 31 dias a ser setado
            if(month == JAN || month == MAR || month == MAY || month == JUL || month == AUG || month == OCT || month == DEC){
                if(rtc.getDay() == 0 || rtc.getDay() > 31){
                    rtc.setDay(1);

                    log::print("Set month incongruence, fallbacking to day 1... - Month changed to: ", month, log::LOG_LEVEL::WARNING);
                }else{
                    log::print("Month changed to: ", month, log::LOG_LEVEL::WARNING);
                }

                rtc.setMonth(month);
                return true;
            }

            //lógica dos meses com 30 dias a ser setado
            if(month == APR || month == JUN || month == SEP || month == NOV){
                if(rtc.getDay() == 0 || rtc.getDay() > 30){
                    rtc.setDay(1);

                    log::print("Set month incongruence, fallbacking to day 1... - Month changed to: ", month, log::LOG_LEVEL::WARNING);
                }else{
                    log::print("Month changed to: ", month, log::LOG_LEVEL::WARNING);
                }

                rtc.setMonth(month);
                return true;
            }

        //caso digitou um número inválido
        }else{
            rtc.setMonth(1);

            log::print("Set month failed, fallbacking to month 1... The month must be between 1 and 12 - INCORRECT MONTH: ", month, log::LOG_LEVEL::ERROR);

            return false;
        }
        }

        bool set_year(uint16_t year){
            if(year == 0){
                log::print("God bless the America! Jesus, have mercy on us... ", "[...]", log::LOG_LEVEL::CRITICAL);
                rtc.setYear(year);
                return true;
            }

            // Se a data atual for 29 de fevereiro,
            if(rtc.getMonth() == FEV && rtc.getDay() == 29){
                // Verifica se o NOVO ano é bissexto
                if(!((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))){
                    rtc.setDay(28);

                    log::print("Year changed with date incongruence, fallbacking day 29 to day 28... New year: ",year,log::LOG_LEVEL::WARNING);
                }
            }
            
            rtc.setYear((year - 2000));
            return true;
        }
        
        bool set_hour(uint8_t hour){
            if(hour >= 0 && hour <= 23){
                log::print("Hour changed to: ", hour, log::LOG_LEVEL::WARNING);
                rtc.setHours(hour);
                return true;
            }else{
                log::print("Set hour failed, fallbacking to hour 0... The hour must be between 0 and 23 - INCORRECT HOUR: ", hour, log::LOG_LEVEL::ERROR);
                rtc.setHours(00);
                return false;
            }
        }

        bool set_minute(uint8_t minute){
            if(minute >= 0 && minute <= 59){
                log::print("Minute changed to: ", minute, log::LOG_LEVEL::WARNING);
                rtc.setMinutes(minute);
                return true;
            }else{
                log::print("Set minute failed, fallbacking to minute 00... The minute must be between 00 and 59 - INCORRECT MINUTE: ", minute, log::LOG_LEVEL::ERROR);
                rtc.setMinutes(00);
                return false;
            }
        }

        bool set_second(uint8_t second){
            if(second >= 0 && second <= 59){
                log::print("Second changed to: ", second, log::LOG_LEVEL::WARNING);
                rtc.setSeconds(second);
                return true;
            }else{
                log::print("Set second failed, fallbacking to second 00... The second must be between 00 and 59 - INCORRECT SECOND: ", second, log::LOG_LEVEL::ERROR);
                rtc.setSeconds(00);
                return false;
            }
        }

        uint8_t get_day(){return rtc.getDay();}
        uint8_t get_month(){return rtc.getMonth();}
        uint16_t get_year(){return (rtc.getYear() + 2000);}
        uint8_t get_hour(){return rtc.getHours();}
        uint8_t get_minute(){return rtc.getMinutes();}
        uint8_t get_second(){return rtc.getSeconds();}

        String get_iso_data(){
            char buffer[25];
            snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02d", get_year(), get_month(), get_day(), get_hour(), get_minute(), get_second());
            return String(buffer);    
        }

        String get_brazil_data(){
            char buffer[25];
            snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d %02d:%02d:%02d", get_day(), get_month(), get_year(), get_hour(), get_minute(), get_second());
            return String(buffer);
        }

        String get_eua_data(){
            char buffer[25];
            snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d %02d:%02d:%02d", get_month(), get_day(), get_year(), get_hour(), get_minute(), get_second());
            return String(buffer);
        }

        String get_compact_data(){
            char buffer[20];
            snprintf(buffer, sizeof(buffer), "%04d%02d%02d_%02d%02d%02d", get_year(), get_month(), get_day(), get_hour(), get_minute(), get_second());
            return String(buffer);
        }

        bool sync_with_ntp_server(){
        //TODO
        }
    };
}

/**
* @brief Variáveis e funções de controle do shell do padrão C
* @details Cuidado, aqui gerencia-se o sistema de usuários, permissões de alteração via comunicação Serial para evitar UARTSPOOFING e login e controle via navegador, todas as funções que um usuário pode executar ficam neste namespace
*/
namespace shell{
    String USER = "serial";
    String USERS = {"serial", "root", "http"};
    String PASSWORDS = {"", "root", "http"};
    String HOSTNAME = "OPTA";
    char PERMISSION = '#'; //# = Administrador e $ = usuário padrão
    String shell_string = USER + "@" + HOSTNAME + "~" + String(PERMISSION) + ">> ";
  
    void update_shell(){
      shell_string = USER + "@" + HOSTNAME + "~" + String(PERMISSION) + ">> ";
    }
  
    void change_user(String new_user){
        USER = new_user;
        update_shell();
    }
  
    void change_hostname(String new_hostname){
    HOSTNAME = new_hostname;
        update_shell();
    }
  
    void change_permission(char new_permission){
        PERMISSION = new_permission;
        update_shell();
    }
  
    /**
    * @brief Parseador de comandos global, engloba as funções que chegam pelo navegador
    * @details Aqui é a máquina de estado de execussão de outras tarefas, leituras, consultas ao banco de dados e todos os comandos do sistema de usuário
    */
    void command_parser(String command_line){
        //TODO
    }
}

namespace log{
    //níveis de debug disponíveis
    enum class LOG_LEVEL : uint8_t{
        DEBUG = 4,
        INFO = 3,
        WARNING = 2,
        ERROR = 1,
        CRITICAL = 0
    };
  
    LOG_LEVEL global_level = LOG_LEVEL::ERROR;
  
    //implementação emergencial pra não bugar o print de log
    void print(String content, String result, LOG_LEVEL level);
  
    //trocar level de debug
    void change_level(LOG_LEVEL new_level){
        String log_prompt = "";
        switch(new_level){
          case LOG_LEVEL::DEBUG:
              log_prompt = "DEBUG";
          break;
          case LOG_LEVEL::INFO:
              log_prompt = "INFO";
          break;
          case LOG_LEVEL::WARNING:
              log_prompt = "WARNING";
          break;
          case LOG_LEVEL::ERROR:
              log_prompt = "ERROR";
          break;
          case LOG_LEVEL::CRITICAL:
              log_prompt = "CRITICAL";
          break;
          default:
              log_prompt = "LOG SYSTEM HAD A BAD ARGUMENT!!!";
          break;
        }
          global_level = new_level;
      
          log::print("System global log settings changed", log_prompt, LOG_LEVEL::WARNING);
    }
  
    //print inteligente dos logs
    void print(String content, String result, LOG_LEVEL level){
        String current_time = "FAZER TEMPO DEPOIS";
        String log_prompt = "";
        uint8_t log_num = 0;

        switch(level){
        case LOG_LEVEL::DEBUG:
            log_prompt = "DEBUG";
            log_num = 4;
        break;
        case LOG_LEVEL::INFO:
            log_prompt = "INFO";
            log_num = 3;
        break;
        case LOG_LEVEL::WARNING:
            log_prompt = "WARNING";
            log_num = 2;
        break;
        case LOG_LEVEL::ERROR:
            log_prompt = "ERROR";
            log_num = 1;
        break;
        case LOG_LEVEL::CRITICAL:
            log_prompt = "CRITICAL";
            log_num = 0;
        break;
        default:
            log_prompt = "LOG SYSTEM HAD A BAD ARGUMENT!!!";
            log_num = 0;
        break;
        }

        //verificação de nível de LOG global
        if(level > global_level){
            return;
        }

        Serial.print('[');
        Serial.print(current_time);
        Serial.print(']');
        Serial.print(" ");
        Serial.print('[');
        Serial.print(log_prompt);
        Serial.print('] ');
        Serial.print(content);
        Serial.print(" : ");
        Serial.println(result);
    }
}

//classe base de sensores
class modbusSensor{
public:
    //construtor
    modbusSensor(uint8_t address, uint32_t baudrate, String name, String location, uint8_t attempts){
      this->attempts = (attempts != NULL && attempts != 0) attempts : this->attempts;
      this->sensor_name = name;
      this->sensor_location = location;
      this->MODBUS_ADDRESS = address;
      this->RTU_BAUDRATE = baudrate;
    }

    //verifica se o init do RTU foi bem sucedido
    bool isReady(){
      if(sensor.init(RTU_BAUDRATE)){
        log::print("Integrated RTU initializaed", "NOTHING", LOG_LEVEL::DEBUG);
        return true;
      }else{
        log::print("Integrated RTU can't initialize", "FISICAL ERROR!", LOG_LEVEL::FATAL);
        return false;
      }
    }

    // Tensões (V)

    double getVoltagePhase1(){
        Measure m = sensor.getVoltagePhase1(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getVoltagePhase2(){
        Measure m = sensor.getVoltagePhase2(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }
    
    double getVoltagePhase3(){
        Measure m = sensor.getVoltagePhase3(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Tensão entre fases (Vlx a Vly)

    double getVoltagePhase12(){
        Measure m = sensor.getVoltagePhase12(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getVoltagePhase23(){
        Measure m = sensor.getVoltagePhase23(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getVoltagePhase31(){
        Measure m = sensor.getVoltagePhase31(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Correntes (A)

    double getCurrentPhase1(){
        Measure m = sensor.getCurrentPhase1(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getCurrentPhase2(){
        Measure m = sensor.getCurrentPhase2(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getCurrentPhase2(){
        Measure m = sensor.getCurrentPhase2(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Potência e frequência total

    double getReactivePowerTotal(){
        Measure m = sensor.getReactivePowerTotal(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getApparentPowerTotal(){
        Measure m = sensor.getApparentPowerTotal(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getPowerFactorTotal(){
        Measure m = sensor.getPowerFactorTotal(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getFrequency(){
        Measure m = sensor.getFrequency(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Potências ativas e Fator de Potência

    double getActivePowerTotal(){
        Measure m = sensor.getActivePowerTotal(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getActivePowerPhase1(){
        Measure m = sensor.getActivePowerPhase1(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getActivePowerPhase2(){
        Measure m = sensor.getActivePowerPhase2(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getActivePowerPhase3(){
        Measure m = sensor.getActivePowerPhase3(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Potências reativas por fase (var)
    
    double getReactivePowerPhase1(){
        Measure m = sensor.getReactivePowerPhase1(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getReactivePowerPhase2(){
        Measure m = sensor.getReactivePowerPhase2(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getReactivePowerPhase3(){
        Measure m = sensor.getReactivePowerPhase3(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Potências aparentes por fase (va)

    double getApparentPowerPhase1(){
        Measure m = sensor.getApparentPowerPhase1(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getApparentPowerPhase2(){
        Measure m = sensor.getApparentPowerPhase2(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getApparentPowerPhase3(){
        Measure m = sensor.getApparentPowerPhase3(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Distorção Harmônica Total das Tensões (%)

    double getVoltagePhase1THD(){
        Measure m = sensor.getVoltagePhase1THD(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getVoltagePhase2THD(){
        Measure m = sensor.getVoltagePhase2THD(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getVoltagePhase3THD(){
        Measure m = sensor.getVoltagePhase3THD(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Distorção Harmônica Total das Correntes (%)

    double getCurrentPhase1THD(){
        Measure m = sensor.getCurrentPhase1THD(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getCurrentPhase2THD(){
        Measure m = sensor.getCurrentPhase2THD(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    double getCurrentPhase3THD(){
        Measure m = sensor.getCurrentPhase3THD(MODBUS_ADDRESS, attempts);

        if(m.isReadError()){
            return NAN;
        }

        return (double)m.mantissa() * pow(10.0, m.exponent());
    }

    // Totalizadores de Energia
    /*
    energia_ativa_importada REAL,   -- kWh
    energia_ativa_exportada REAL,   -- kWh
    energia_reativa_total REAL,     -- kvarh
    tarifa_ativa INTEGER,           -- Coeficiente de tarifa ativa
    */

private:
    //baudrate do RTU
    uint32_t RTU_BAUDRATE;
    //objeto de sensor
    Finder7M sensor; //TODO
    //variável nome
    String sensor_name;
    //variável localização
    String sensor_location;
    //número de tentativas de leitura/escrita antes de retorno de erro
    uint8_t attempts=3;
    //variável endereço modbus
    constexpr uint8_t MODBUS_ADDRESS;
}

//Orquestrador de tarefas
scheduler::LogicalTimedThread task_manager(250);

void setup(){
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    //inicialização do Little File System
    if(!LittleFS.begin(true)){
        Serial.println("Erro fatal ao montar o LittleFS"d);
        return;
    }
}

void loop(){
    if(task_manager.ready()){
        Serial.println("impresso a cada 1s");
        (digitalRead(LED_BUILTIN) == HIGH) ? digitalWrite(LED_BUILTIN, LOW) : digitalWrite(LED_BUILTIN, HIGH);
    }
}
