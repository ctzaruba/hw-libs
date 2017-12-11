#ifndef _BYZANCE_DEBUG_H
#define _BYZANCE_DEBUG_H

//#include "ByzanceLogger.h"

/*
 * GLOBÁLNÍ DEFINE, nehrabat do toho
 */

#define DEBUG_LEVEL_LOG				-1	// LOG se vypíše vždy (katastrofické selhání a tak)
#define DEBUG_LEVEL_NONE			0	// vypnutý debug (krom LOGů)
#define DEBUG_LEVEL_ERROR			1	// chybové stavy
#define DEBUG_LEVEL_WARNING			2	// warningy
#define DEBUG_LEVEL_INFO			3	// informační hlášky (např. že program vlezl do určité sekce, vykonává nějaký proces a tak)
#define DEBUG_LEVEL_DEBUG			4	// debugovací hlášky, podorobnější než INFO, ale ne zas tak podrobný jako trace
#define DEBUG_LEVEL_TRACE			5	// super-podrobné nedůležité věci, např. že program vlezl nebo vylezl z/do funkce a tak

enum DebugLevel {
    DEBUG_LEVEL_LOG_NEW = -1,
    DEBUG_LEVEL_NONE_NEW = 0,
    DEBUG_LEVEL_ERROR_NEW = 1,
    DEBUG_LEVEL_WARNING_NEW = 2,
    DEBUG_LEVEL_INFO_NEW = 3,
    DEBUG_LEVEL_DEBUG_NEW = 4,
    DEBUG_LEVEL_TRACE_NEW = 5
};

/*
 * ZAP/VYP makra, nehrabat do toho
 */
#ifndef ON
#define ON	1
#endif

#ifndef OFF
#define OFF 0
#endif

/*********************************************************************************************
 *
 * DEBUG JEDNOTLIVÝCH KOMPONENT
 * KAŽDOU LZE ZAPNOUT NEBO VYPNOUT A NASTAVIT JEJÍ LEVEL
 *
 * ABY TO FUNGOVALO, JE TŘEBA MÍT V MAINU ZAPLÝ DEBUGGER A SPRÁVNĚ NASTAVENÝ GLOBÁLNÍ LEVEL
 *
 *********************************************************************************************/

/*
 * the real main file (it runs init and loop functions)
 */
constexpr bool main_DEBUGGING = true;
constexpr DebugLevel main_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Countdown class
 */
constexpr bool countdown_DEBUGGING = true;
constexpr DebugLevel countdown_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Core class common for all targets
 */
#define COMMANDER_DEBUGGING						ON
#define COMMANDER_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Core class common for all targets
 */
constexpr bool core_DEBUGGING = true;
constexpr DebugLevel core_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Hlavní Byzance vlákno
 */
constexpr bool byzance_DEBUGGING = true;
constexpr DebugLevel byzance_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * MQTT Client
 */
constexpr bool Client_DEBUGGING = true;
constexpr DebugLevel Client_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * LowpanBR
 */
constexpr bool LowpanBR_DEBUGGING = true;
constexpr DebugLevel LowpanBR_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * DNS64
 */
constexpr bool DNS64_DEBUGGING = true;
constexpr DebugLevel DNS64_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * HTTP Server
 */
constexpr bool HttpServer_DEBUGGING = true;
constexpr DebugLevel HttpServer_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * HTML Page parser
 */
constexpr bool HTMLParser_DEBUGGING = true;
constexpr DebugLevel HTMLParser_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Byzance Parser (digital/analog/meessage) packets
 */
constexpr bool ByzanceParser_DEBUGGING = true;
constexpr DebugLevel ByzanceParser_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * PAHO knihovna
 */
constexpr bool paho_DEBUGGING = true;
constexpr DebugLevel paho_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * MQTTSocket - vec, co se predava do PAHO
 */
constexpr bool MQTTSocket_DEBUGGING = true;
constexpr DebugLevel MQTTSocket_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Watchdog
 */
constexpr bool Watchdog_DEBUGGING = true;
constexpr DebugLevel Watchdog_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * LED module component
 */
constexpr bool LedModule_DEBUGGING = true;
constexpr DebugLevel LedModule_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Connector - komponenta na posilani dat mezi dvema deskama
 */
constexpr bool connector_DEBUGGING = true;
constexpr DebugLevel connector_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Configurator - trida pro udrzovani configu
 */
#define CONFIGURATOR_DEBUGGING				OFF
#define CONFIGURATOR_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Byzance Worker
 */
constexpr bool Worker_DEBUGGING = true;
constexpr DebugLevel Worker_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Všechno, co ve Workerovi spadne do topicu Commands
 */
constexpr bool MQTTCommands_DEBUGGING = true;
constexpr DebugLevel MQTTCommands_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Všechno, co ve Workerovi spadne do topicu Settings
 */
constexpr bool MQTTSettings_DEBUGGING = true;
constexpr DebugLevel MQTTSettings_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Všechno, co ve Workerovi spadne do topicu Info
 */
constexpr bool MQTTInfo_DEBUGGING = true;
constexpr DebugLevel MQTTInfo_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Modul externí flashky
 */
#define SPIFLASH_DEBUGGING  				OFF
#define SPIFLASH_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Modul externí flashky
 */
#define EXTMEM_DEBUGGING  					ON
#define EXTMEM_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Modul interní flashky
 */
#define INTMEM_DEBUGGING  					ON
#define INTMEM_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Flash API pro uživatele
 */
constexpr bool flash_DEBUGGING = true;
constexpr DebugLevel flash_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * MQTT buffer třída
 */
constexpr bool MqttBuffer_DEBUGGING = true;
constexpr DebugLevel MqttBuffer_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * JSON třída
 */
constexpr bool json_DEBUGGING = true;
constexpr DebugLevel json_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Rutiny pro update binarek
 */
#define BINARY_DEBUGGING					ON
#define BINARY_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Binary manager
 */
#define BINMANAGER_DEBUGGING				ON
#define BINMANAGER_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * MQTT manager
 */
#define MQTTMANAGER_DEBUGGING				ON
#define MQTTMANAGER_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * I2C pin expander
 */
constexpr bool TCA6424A_DEBUGGING = true;
constexpr DebugLevel TCA6424A_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * LED driver
 */
constexpr bool TLC59116_DEBUGGING = true;
constexpr DebugLevel TLC59116_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * TK3G lib
 */
constexpr bool TK3G_DEBUGGING = true;
constexpr DebugLevel TK3G_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * Seven segment driver on LED shield
 */
constexpr bool TripleSevenSeg_DEBUGGING = true;
constexpr DebugLevel TripleSevenSeg_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * TLSSocket
 */
constexpr bool TLSSocket_DEBUGGING = true;
constexpr DebugLevel TLSSocket_DEBUGGING_LEVEL = DEBUG_LEVEL_ERROR_NEW;

/*
 * CLV motor driver
 */
#define ROLLERDRIVE_DEBUGGING				ON
#define ROLLERDRIVE_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

/*
 * USED IN BOOTLOADER ONLY
 */
#define DEFAULTS_DEBUGGING					OFF
#define DEFAULTS_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

#define BACKUP_DEBUGGING					ON
#define BACKUP_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

#define BOOTLOADER_COMMANDS_DEBUGGING		ON
#define BOOTLOADER_COMMANDS_DEBUGGING_LEVEL	DEBUG_LEVEL_ERROR

#define __LOG(...) __LOG_WRAP(__FUNCTION__, __LINE__, __VA_ARGS__)
#define __ERROR(...) __ERROR_WRAP(__FUNCTION__, __LINE__, __VA_ARGS__)
#define __WARNING(...) __WARNING_WRAP(__FUNCTION__, __LINE__, __VA_ARGS__)
#define __INFO(...) __INFO_WRAP(__FUNCTION__, __LINE__, __VA_ARGS__)
#define __DEBUG(...) __DEBUG_WRAP(__FUNCTION__, __LINE__, __VA_ARGS__)
#define __TRACE(...) __TRACE_WRAP(__FUNCTION__, __LINE__, __VA_ARGS__)

#define REGISTER_DEBUG_FUNC(component, level) \
template <typename... Args> \
inline void __##level##_WRAP(const char* func, int line, Args&& ... args) { \
    if ( component##_DEBUGGING && component##_DEBUGGING_LEVEL >= DEBUG_LEVEL_##level ) \
        ByzanceLogger::new_log(LOGGER_LEVEL_##level, #component, func, line, std::forward<Args>(args)...); \
}

/*
 * Used in firmware
 */
#define REGISTER_DEBUG(component) \
    REGISTER_DEBUG_FUNC(component, LOG) \
    REGISTER_DEBUG_FUNC(component, ERROR) \
    REGISTER_DEBUG_FUNC(component, WARNING) \
    REGISTER_DEBUG_FUNC(component, INFO) \
    REGISTER_DEBUG_FUNC(component, DEBUG) \
    REGISTER_DEBUG_FUNC(component, TRACE)

#endif /* _BYZANCE_DEBUG_H */
