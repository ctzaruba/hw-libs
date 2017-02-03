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
 * Hlavní Byzance vlákno
 */
#define BYZANCE_DEBUGGING					OFF
#define BYZANCE_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * NRF905 driver
 */
#define WIRELESS_DEBUGGING  				OFF
#define WIRELESS_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

/*
 * MQTT Client
 */
#define CLIENT_DEBUGGING					OFF
#define CLIENT_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * HTTP Server
 */
#define SERVER_DEBUGGING					OFF
#define SERVER_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Byzance Worker
 */
#define WORKER_DEBUGGING					OFF
#define WORKER_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * WIFI
 */
#define WIFI_DEBUGGING						OFF
#define WIFI_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * Byzance Parser
 */
#define PARSER_DEBUGGING					OFF
#define PARSER_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * PAHO knihovna (vyzahuje veci typu Rc XX from receiving packet...)
 */
#define PAHO_DEBUGGING						OFF
#define PAHO_DEBUGGING_LEVEL				DEBUG_LEVEL_ERROR

/*
 * MQTTSocket, vec co zaobaluje Wifi a Ethernet socket tak, aby se dal predat MQTT Clientu
 */
#define MQTTSOCKET_DEBUGGING				OFF
#define MQTTSOCKET_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Watchdog
 */
#define WATCHDOG_DEBUGGING					OFF
#define WATCHDOG_DEBUGGING_LEVEL			DEBUG_LEVEL_ERROR

/*
 * Všechno, co ve Workerovi spadne do topicu Commands
 */
#define TOPIC_COMMANDS_DEBUGGING  			OFF
#define TOPIC_COMMANDS_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE

/*
 * Všechno, co ve Workerovi spadne do topicu Settings
 */
#define TOPIC_SETTINGS_DEBUGGING  			OFF
#define TOPIC_SETTINGS_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE

/*
 * Všechno, co ve Workerovi spadne do topicu Info
 */
#define TOPIC_INFO_DEBUGGING  				OFF
#define TOPIC_INFO_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

/*
 * Modul externí flashky
 */
#define EXTMEM_DEBUGGING  					OFF
#define EXTMEM_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Modul interní flashky
 */
#define INTMEM_DEBUGGING  					OFF
#define INTMEM_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE



/*
 * MQTT buffer třída
 */
#define MQTTBUFFER_DEBUGGING  				OFF
#define MQTTBUFFER_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

/*
 * JSON třída
 */
#define JSON_DEBUGGING  					OFF
#define JSON_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Obecne veci senderu.
 */
#define SENDER_DEBUGGING  					OFF
#define SENDER_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

/*
 * Specificke veci Senderu: device manager.
 */
#define SENDER_DEV_MAN_DEBUGGING  			OFF
#define SENDER_DEV_MAN_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE

/*
 * Specificke veci Senderu: device manager.
 */
#define SENDER_RADIO_MAN_DEBUGGING  		OFF
#define SENDER_RADIO_MAN_DEBUGGING_LEVEL	DEBUG_LEVEL_TRACE

/*
 * Specificke veci Senderu: ping.
 */
#define SENDER_PING_DEBUGGING  				OFF
#define SENDER_PING_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE


/*
 * Specificke veci Senderu: beacon.
 */
#define SENDER_BEACON_DEBUGGING  			OFF
#define SENDER_BEACON_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE




/*
 * Obecne veci plus vrstvy (core veci).
 */
#define PROT_PLUS_DEBUGGING					OFF
#define PROT_PLUS_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

/*
 * Specificke veci plus vrstvy: enumerace.
 */
#define PROT_PLUS_ENUM_DEBUGGING			OFF
#define PROT_PLUS_ENUM_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE

/*
 * Specificke veci plus vrstvy: beacon.
 */
#define PROT_PLUS_BEACON_DEBUGGING			OFF
#define PROT_PLUS_BEACON_DEBUGGING_LEVEL	DEBUG_LEVEL_TRACE

/*
 * Specificke veci plus vrstvy: ping.
 */
#define PROT_PLUS_PING_DEBUGGING			OFF
#define PROT_PLUS_PING_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE


/*
 * Specificke veci plus vrstvy: binarka.
 */
#define PROT_PLUS_BIN_DEBUGGING				OFF
#define PROT_PLUS_BIN_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE




#define WRLS_PROT_DEBUGGING					OFF
#define WRLS_PROT_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

#define WRLS_PCKT_DEBUGGING					OFF
#define WRLS_PCKT_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

#define SERIAL_PROT_DEBUGGING				OFF
#define SERIAL_PROT_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

#define PROT_BASE_DEBUGGING					ONFF
#define PROT_BASE_DEBUGGING_LEVEL			DEBUG_LEVEL_TRACE

#define DEVLIST_DEBUGGING					OFF
#define DEVLIST_DEBUGGING_LEVEL				DEBUG_LEVEL_TRACE

#define BYZANCE_DEVICE_DEBUGGING			OFF
#define BYZANCE_DEVICE_DEBUGGING_LEVEL		DEBUG_LEVEL_TRACE





#endif /* _BYZANCE_DEBUG_H */
