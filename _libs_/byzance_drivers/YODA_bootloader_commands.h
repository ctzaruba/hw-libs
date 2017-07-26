#ifndef YODA_BOOTLOADER_COMMANDS_H
#define YODA_BOOTLOADER_COMMANDS_H

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
#include "mbed.h"
#include "ExtMem.h"
#include "extmem_config.h"
#include "devlist_structs.h"
#include "support_functions.h"
#include "YODA_bootloader_defaults.h"
#include "memsize.h"
#include "YODA_bootloader_version.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "YODA_binary_routines.h"
#include "YODA_backup_firmware.h"
#include "otp.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#ifndef BOOTLOADER_COMMANDS_DEBUGGING_LEVEL
#define BOOTLOADER_COMMANDS_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if BOOTLOADER_COMMANDS_DEBUGGING
	#if BOOTLOADER_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BOOTLOADER_COMMANDS_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BOOTLOADER_COMMANDS_LOG(...);		{}
	#endif

	#if BOOTLOADER_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BOOTLOADER_COMMANDS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BOOTLOADER_COMMANDS_ERROR(...);		{}
	#endif

	#if BOOTLOADER_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BOOTLOADER_COMMANDS_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BOOTLOADER_COMMANDS_WARNING(...);	{}
	#endif

	#if BOOTLOADER_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BOOTLOADER_COMMANDS_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BOOTLOADER_COMMANDS_INFO(...);	{}
	#endif

	#if BOOTLOADER_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BOOTLOADER_COMMANDS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BOOTLOADER_COMMANDS_DEBUG(...);		{}
	#endif

	#if BOOTLOADER_COMMANDS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BOOTLOADER_COMMANDS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BOOTLOADER_COMMANDS_TRACE(...);		{}
	#endif

#else
	#define BOOTLOADER_COMMANDS_LOG(...);		{}
	#define BOOTLOADER_COMMANDS_ERROR(...);		{}
	#define BOOTLOADER_COMMANDS_WARNING(...);	{}
	#define BOOTLOADER_COMMANDS_INFO(...);		{}
	#define BOOTLOADER_COMMANDS_DEBUG(...);		{}
	#define BOOTLOADER_COMMANDS_TRACE(...);		{}
#endif

#include <string>
using namespace std;

typedef enum
{
	BOOTLOADER_COMMAND_OK		= 0x00, // vsechno v pohode
	BOOTLOADER_COMMAND_ERROR	= 0x01
} boot_cmd_t;

/*
 * COMMAND PERMISSIONS
 */
#define PERMISSION_READ		"r"
#define PERMISSION_WRITE	"w"
#define PERMISSION_RW		"rw"

/****************************************************************
 ****************************************************************
 **********			 BOOTLOADER COMMANDS
 ****************************************************************
 ****************************************************************/

/**********************************************
 *
 * Read commands (without parameter)
 *
 **********************************************/

// show help
#define BOOTLOADER_COMMAND_HELP							(const char*)"help"

// overview of parameters
#define BOOTLOADER_COMMAND_OVERVIEW						(const char*)"overview"

// version of bootloader
#define BOOTLOADER_COMMAND_INFO_BOOTLOADER				(const char*)"info_bootloader"

// version of firmware
#define BOOTLOADER_COMMAND_INFO_FIRMWARE				(const char*)"info_firmware"

// version of backup
#define BOOTLOADER_COMMAND_INFO_BACKUP					(const char*)"info_backup"

// version of buffer
#define BOOTLOADER_COMMAND_INFO_BUFFER					(const char*)"info_buffer"

// restart MCU
#define BOOTLOADER_COMMAND_RESTART						(const char*)"restart"

// type of target
#define BOOTLOADER_COMMAND_TARGET						(const char*)"target"

// yoda fullid
#define BOOTLOADER_COMMAND_FULLID						(const char*)"fullid"

// hash
#define BOOTLOADER_COMMAND_HASH							(const char*)"hash"

// trusted
#define BOOTLOADER_COMMAND_TRUSTED						(const char*)"trusted"

// if previous launch was unsuccesfull and autobackup if off
// this command allows manually reset launch flag after new working binary is manually uploaded
#define BOOTLOADER_COMMAND_LAUNCH_RESET					(const char*)"launch_reset"

// velikost pameti
#define BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER			(const char*)"memsize_bootloader"
#define BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE				(const char*)"memsize_firmware"
#define BOOTLOADER_COMMAND_MEMSIZE_BUFFER				(const char*)"memsize_buffer"

// format memory
#define BOOTLOADER_COMMAND_FORMAT_INTMEM				(const char*)"format_intmem"
#define BOOTLOADER_COMMAND_FORMAT_EXTMEM				(const char*)"format_extmem"

// firmware functions
#define BOOTLOADER_COMMAND_FIRMWARE_BACKUP				(const char*)"firmware_backup"
#define BOOTLOADER_COMMAND_FIRMWARE_RESTORE				(const char*)"firmware_restore"

// set defaults
#define BOOTLOADER_COMMAND_SET_DEFAULTS					(const char*)"set_defaults"

// devlist
#define BOOTLOADER_COMMAND_DEVLIST_CLEAR				(const char*)"devlist_clear"
#define BOOTLOADER_COMMAND_DEVLIST_COUNTER				(const char*)"devlist_counter"
#define BOOTLOADER_COMMAND_DEVLIST_LIST					(const char*)"devlist_list"

/**********************************************
 *
 * Read and write commands (with and without parameter)
 *
 **********************************************/

/*
 * NORMAL connection
 * manage normal MQTT connection
 */
#define BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME			(const char*)"normal_mqtt_hostname"
#define BOOTLOADER_COMMAND_NORMAL_MQTT_PORT				(const char*)"normal_mqtt_port"
#define BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME			(const char*)"normal_mqtt_username"
#define BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD			(const char*)"normal_mqtt_password"

/*
 * BACKUP connection
 * manage backup MQTT connection
 */
#define BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME			(const char*)"backup_mqtt_hostname"
#define BOOTLOADER_COMMAND_BACKUP_MQTT_PORT				(const char*)"backup_mqtt_port"
#define BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME			(const char*)"backup_mqtt_username"
#define BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD			(const char*)"backup_mqtt_password"

/*
 * WIFI
 * manage wireless connection
 */
#define BOOTLOADER_COMMAND_WIFI_SSID					(const char*)"wifi_ssid"
#define BOOTLOADER_COMMAND_WIFI_PASSWORD				(const char*)"wifi_password"

/*
 * Alias
 * used for better device recognition in human readable format (ASCII)
 */
#define BOOTLOADER_COMMAND_ALIAS						(const char*)"alias"

/*
 * MAC address
 * manage MAC address
 */
#define BOOTLOADER_COMMAND_MAC							(const char*)"mac"

/*
 * BOOTLOADER REPORT
 * enable or disable text bootloader report
 */
#define BOOTLOADER_COMMAND_BOOTLOADER_REPORT			(const char*)"bootloader_report"

/*
 * WATCHDOG ENABLED
 * enable or disable watchdog
 */
#define BOOTLOADER_COMMAND_WATCHDOG_ENABLED				(const char*)"watchdog_enabled"

/*
 * WATCHDOG TIME
 * enable or disable watchdog
 */
#define BOOTLOADER_COMMAND_WATCHDOG_TIME				(const char*)"watchdog_time"

/*
 * AUTOBACKUP
 * enable or disable firmware autobackup feature
 */
#define BOOTLOADER_COMMAND_AUTOBACKUP					(const char*)"autobackup"

/*
 * NETSOURCE
 * enable or disable netsource (preferred internet interface)
 */
#define BOOTLOADER_COMMAND_NETSOURCE					(const char*)"netsource"

/*
 * CONFIGURED
 * manage if bootloader is configured
 */
#define BOOTLOADER_COMMAND_CONFIGURED					(const char*)"configured"

/*
 * TIMESTAMP
 * manage RTC settings
 */
#define BOOTLOADER_COMMAND_TIMESTAMP					(const char*)"timestamp"

/*
 * BACKUPTIME
 * after how many second automatic backup is processed
 */
#define BOOTLOADER_COMMAND_BACKUPTIME					(const char*)"backuptime"

/*
 * WEBVIEW
 * enable or disable HTTP webview
 */
#define BOOTLOADER_COMMAND_WEBVIEW						(const char*)"webview"

/*
 * WEBPORT
 * config HTTP webview port
 */
#define BOOTLOADER_COMMAND_WEBPORT						(const char*)"webport"

/*
 * TIMEOFFSET
 * offset from UTC time
 */
#define BOOTLOADER_COMMAND_TIMEOFFSET					(const char*)"timeoffset"

/*
 * TIMESYNC
 * enable or disable time syncing from servers
 */
#define BOOTLOADER_COMMAND_TIMESYNC						(const char*)"timesync"

/*
 * LOWPANBR
 * enable or disable lowpan border router feature
 */
#define BOOTLOADER_COMMAND_LOWPANBR						(const char*)"lowpanbr"

/*
 * RESTARTBL
 * restart device to bootloader
 */
#define BOOTLOADER_COMMAND_RESTARTBL					(const char*)"restartbl"

/*
 * REVISION
 * set board revision ID to OTP
 */
#define BOOTLOADER_COMMAND_REVISION						(const char*)"revision"

/**********************************************
 *
 * Write commands only (parameter only)
 *
 **********************************************/

/*
 * WIFIBRIDGE
 * enable ESP8266 bridge mode
 */
#define BOOTLOADER_COMMAND_WIFIBRIDGE					(const char*)"wifibridge"

/*
 * WIFIPROGRAM
 * enable ESP8266 programming mode
 */
#define BOOTLOADER_COMMAND_WIFIPROGRAM					(const char*)"wifiprogram"

/*
 * WIFI ACCESS POINT
 * switch ESP8266 to access point mode
 */
#define BOOTLOADER_COMMAND_WIFIAP						(const char*)"wifiap"

/*
 * UPLOAD START
 * start firmware upload
 */
#define BOOTLOADER_COMMAND_UPLOAD_START					(const char*)"upload_start"

/*
 * UPLOAD DATA
 * part of firmware
 */
#define BOOTLOADER_COMMAND_UPLOAD_DATA					(const char*)"upload_data"

/*
 * UPLOAD END
 * end firmware upload
 */
#define BOOTLOADER_COMMAND_UPLOAD_END					(const char*)"upload_end"

/*
 * UPDATE
 * update given component with uploaded data
 */
#define BOOTLOADER_COMMAND_UPDATE						(const char*)"update"

/****************************************************************
 *
 * END OF COMMANDS
 *
 ****************************************************************/

boot_cmd_t	process_command(ExtMem *extmem, IntMem* intmem, struct_config_yoda *config, DigitalOut &ledSys, string &cmd);
void		show_mqtt_connection(struct_mqtt *mqtt, const char* prefix);

#endif /* TARGETS DEFINED */

#endif  /* YODA_BOOTLOADER_COMMANDS_H */
