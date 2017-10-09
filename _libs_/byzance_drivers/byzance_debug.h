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
 * Core class common for all targets
 */
#define MAIN_DEBUGGING						ON
#define MAIN_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR


/*
 * Core class common for all targets
 */
#define COUNTDOWN_DEBUGGING						ON
#define COUNTDOWN_DEBUGGING_LEVEL				DEBUG_LEVEL_WARNING

/*
 * Core class common for all targets
 */
#define COMMANDER_DEBUGGING						ON
#define COMMANDER_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Core class common for all targets
 */
#define CORE_DEBUGGING						ON
#define CORE_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Hlavní Byzance vlákno
 */
#define BYZANCE_DEBUGGING					ON
#define BYZANCE_DEBUGGING_LEVEL				DEBUG_LEVEL_WARNING

/*
 * NRF905 driver
 */
#define WIRELESS_DEBUGGING  				ON
#define WIRELESS_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR


/*
 * MQTT Client
 */
#define CLIENT_DEBUGGING					ON
#define CLIENT_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * LowpanBR
 */
#define LOWPAN_DEBUGGING					ON
#define LOWPAN_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * DNS64
 */
#define DNS64_DEBUGGING					ON
#define DNS64_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * HTTP Server
 */
#define SERVER_DEBUGGING					ON
#define SERVER_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Byzance Worker
 */
#define WORKER_DEBUGGING					ON
#define WORKER_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * WIFI
 */
#define WIFI_DEBUGGING						ON
#define WIFI_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Byzance Parser
 */
#define PARSER_DEBUGGING					ON
#define PARSER_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * PAHO knihovna (vyzahuje veci typu Rc XX from receiving packet...)
 */
#define PAHO_DEBUGGING						ON
#define PAHO_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * MQTTSocket, vec co zaobaluje Wifi a Ethernet socket tak, aby se dal predat MQTT Clientu
 */
#define MQTTSOCKET_DEBUGGING				ON
#define MQTTSOCKET_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Watchdog
 */
#define WATCHDOG_DEBUGGING					ON
#define WATCHDOG_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * LED module component
 */
#define LEDMODULE_DEBUGGING					ON
#define LEDMODULE_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Connector - komponenta na posilani dat mezi dvema deskama
 */
#define CONNECTOR_DEBUGGING					OFF
#define CONNECTOR_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Configurator - trida pro udrzovani configu
 */
#define CONFIGURATOR_DEBUGGING				OFF
#define CONFIGURATOR_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Všechno, co ve Workerovi spadne do topicu Commands
 */
#define TOPIC_COMMANDS_DEBUGGING  			ON
#define TOPIC_COMMANDS_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Všechno, co ve Workerovi spadne do topicu Settings
 */
#define TOPIC_SETTINGS_DEBUGGING  			ON
#define TOPIC_SETTINGS_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Všechno, co ve Workerovi spadne do topicu Info
 */
#define TOPIC_INFO_DEBUGGING  				ON
#define TOPIC_INFO_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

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
#define FLASH_DEBUGGING  					ON
#define FLASH_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * MQTT buffer třída
 */
#define MQTTBUFFER_DEBUGGING  				ON
#define MQTTBUFFER_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * JSON třída
 */
#define JSON_DEBUGGING  					ON
#define JSON_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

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
 * I2C pin expander
 */
#define TCA6424A_DEBUGGING					ON
#define TCA6424A_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * TK3G lib
 */
#define TK3G_DEBUGGING						ON
#define TK3G_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Obecne veci senderu.
 */
#define SENDER_DEBUGGING  					ON
#define SENDER_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Specificke veci Senderu: device manager.
 */
#define SENDER_DEV_MAN_DEBUGGING  			ON
#define SENDER_DEV_MAN_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Specificke veci Senderu: device manager.
 */
#define SENDER_RADIO_MAN_DEBUGGING  		ON
#define SENDER_RADIO_MAN_DEBUGGING_LEVEL	DEBUG_LEVEL_ERROR

/*
 * Specificke veci Senderu: ping.
 */
#define SENDER_PING_DEBUGGING  				ON
#define SENDER_PING_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR


/*
 * Specificke veci Senderu: beacon.
 */
#define SENDER_BEACON_DEBUGGING  			ON
#define SENDER_BEACON_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Obecne veci plus vrstvy (core veci).
 */
#define PROT_PLUS_DEBUGGING					ON
#define PROT_PLUS_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Specificke veci plus vrstvy: enumerace.
 */
#define PROT_PLUS_ENUM_DEBUGGING			ON
#define PROT_PLUS_ENUM_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Specificke veci plus vrstvy: beacon.
 */
#define PROT_PLUS_BEACON_DEBUGGING			ON
#define PROT_PLUS_BEACON_DEBUGGING_LEVEL	DEBUG_LEVEL_ERROR

/*
 * Specificke veci plus vrstvy: ping.
 */
#define PROT_PLUS_PING_DEBUGGING			ON
#define PROT_PLUS_PING_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR


/*
 * Specificke veci plus vrstvy: binarka.
 */
#define PROT_PLUS_BIN_DEBUGGING				OFF
#define PROT_PLUS_BIN_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR

/*
 * Blitka o stavu protocol plus
 */
#define PROT_PLUS_STATE_DEBUGGING			ON
#define PROT_PLUS_STATE_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR


#define WRLS_PROT_DEBUGGING					ON
#define WRLS_PROT_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

#define WRLS_PCKT_DEBUGGING					ON
#define WRLS_PCKT_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

#define SERIAL_PROT_DEBUGGING				ON
#define SERIAL_PROT_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

#define PROT_BASE_DEBUGGING					ON
#define PROT_BASE_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

#define DEVLIST_DEBUGGING					ON
#define DEVLIST_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

#define BYZANCE_DEVICE_DEBUGGING			ON
#define BYZANCE_DEVICE_DEBUGGING_LEVEL		DEBUG_LEVEL_ERROR


/*
 * USED IN BOOTLOADER ONLY
 */
#define DEFAULTS_DEBUGGING					OFF
#define DEFAULTS_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

#define BACKUP_DEBUGGING					ON
#define BACKUP_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

#define BOOTLOADER_COMMANDS_DEBUGGING		ON
#define BOOTLOADER_COMMANDS_DEBUGGING_LEVEL	DEBUG_LEVEL_ERROR

#endif /* _BYZANCE_DEBUG_H */
