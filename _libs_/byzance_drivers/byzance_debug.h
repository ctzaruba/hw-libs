#ifndef _BYZANCE_DEBUG_H
#define _BYZANCE_DEBUG_H

#include "ByzanceLogger.h"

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
#define BYZANCE_DEBUGGING			OFF
#define BYZANCE_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * MQTT Client
 */
#define CLIENT_DEBUGGING			OFF
#define CLIENT_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * HTTP Server
 */
#define SERVER_DEBUGGING			OFF
#define SERVER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * Byzance Worker
 */
#define WORKER_DEBUGGING			OFF
#define WORKER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * WIFI
 */
#define WIFI_DEBUGGING				OFF
#define WIFI_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * Byzance Parser
 */
#define PARSER_DEBUGGING			OFF
#define PARSER_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * PAHO knihovna (vyzahuje veci typu Rc XX from receiving packet...)
 */
#define PAHO_DEBUGGING			OFF
#define PAHO_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

/*
 * MQTTSocket, vec co zaobaluje Wifi a Ethernet socket tak, aby se dal predat MQTT Clientu
 */
#define MQTTSOCKET_DEBUGGING			OFF
#define MQTTSOCKET_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE

#endif /* _BYZANCE_DEBUG_H */
