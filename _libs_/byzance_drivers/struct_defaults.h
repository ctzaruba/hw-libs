#ifndef DEFAULTS_H
#define DEFAULTS_H

#include "enum_netsource.h"

// obecna neinicializovana polozka
#define DEFAULTS_UNKNOWN_VALUE				0xFFFFFFFF

// MQTT defaults
#define DEFAULTS_MQTT_MAIN_HOSTNAME			(const char*)"main.homer.byzance.cz"		// user configurable
#define DEFAULTS_MQTT_MAIN_PORT				(uint32_t)1881								// user configurable
#define DEFAULTS_MQTT_BACKUP_HOSTNAME		(const char*)"backup.homer.byzance.cz"		// user configurable
#define DEFAULTS_MQTT_BACKUP_PORT			(uint32_t)1881								// user configurable

#define DEFAULTS_MQTT_USERNAME				(const char*)"user"            	// user configurable
#define DEFAULTS_MQTT_PASSWORD				(const char*)"pass"            	// user configurable

// configuration
#define DEFAULTS_CONF_FLASHFLAG				0                              	// managed by byzance
#define DEFAULTS_CONF_AUTOBACKUP			1                              	// user configurable
#define DEFAULTS_CONF_BOOTLOADER_REPORT		0                          		// user configurable
#define DEFAULTS_CONF_WATCHDOG_ENABLED		1                          		// user configurable
#define DEFAULTS_CONF_WATCHDOG_TIME			30                           	// user configurable
#define DEFAULTS_CONF_NETSOURCE				NETSOURCE_ETHERNET             	// user configurable
#define DEFAULTS_CONF_CONFIGURED			0                              	// user configurable
#define DEFAULTS_CONF_LAUNCHED				0                              	// managed by byzance
#define DEFAULTS_CONF_ALIAS					""                       		// user configurable
#define DEFAULTS_CONF_RECONNECT				15                             	// user configurable
#define DEFAULTS_CONF_ENCRYPTION			0                             	// user configurable
#define DEFAULTS_CONF_WEBVIEW				1                               // user configurable
#define DEFAULTS_CONF_WEBPORT				80                              // user configurable
#define DEFAULTS_CONF_TIMEOFFSET			0                             	// user configurable
#define DEFAULTS_CONF_TIMESYNC				1                              	// user configurable
#define DEFAULTS_CONF_LOWPANBR				0                              	// user configurable
#define DEFAULTS_CONF_RESTARTBL				0                              	// user configurable
#define DEFAULTS_CONF_AUTOJUMP				300                            	// user configurable
#define DEFAULTS_CONF_LASTPART				0                            	// managed by byzance
#define DEFAULTS_CONF_RESTORED				0                           	// managed by byzance

// binary defaults
#define DEFAULTS_BIN_SIZE					0                               // managed by byzance
#define DEFAULTS_BIN_CRC					0                               // managed by byzance
#define DEFAULTS_BIN_BUILD_ID				""                       		// managed by byzance
#define DEFAULTS_BIN_VERSION				""                       		// managed by byzance
#define DEFAULTS_BIN_TIMESTAMP				0								// managed by byzance
#define DEFAULTS_BIN_USR_VERSION			""                       		// managed by byzance
#define DEFAULTS_BIN_USR_NAME				""                       		// managed by byzance
#define DEFAULTS_BIN_STATE					BINSTRUCT_STATE_INVALID         // managed by byzance

// keymanager defaults
#define DEFAULTS_KEYMANAGER_NAME			(const char*)"byzance"								// user configurable
#define DEFAULTS_KEYMANAGER_KEY				(const char*)"a0a1a2a3a4a5a6a7a8a9aaabacadaeaf" 	// user configurable


#endif /* DEFAULTS_H */
