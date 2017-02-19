#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

#ifndef DEVICEG2_BOOTLOADER_COMMANDS_H
#define DEVICEG2_BOOTLOADER_COMMANDS_H

// HAL bootloader compatibility
#include "main.h"
#include "deviceG2_leds.h"
#ifdef __cplusplus
 extern "C" {
#endif

#include "IntMem.h"
#include "intmem_config.h"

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

// restart MCU
#define BOOTLOADER_COMMAND_RESTART						(const char*)"restart"

// type of target
#define BOOTLOADER_COMMAND_TARGET						(const char*)"target"

// yoda fullid
#define BOOTLOADER_COMMAND_FULLID						(const char*)"fullid"

// if previous launch was unsuccesfull and autobackup if off
// this command allows manually reset launch flag after new working binary is manually uploaded
#define BOOTLOADER_COMMAND_LAUNCH_RESET					(const char*)"launch_reset"

// velikost pameti
#define BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER			(const char*)"memsize_bootloader"
#define BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE				(const char*)"memsize_firmware"
#define BOOTLOADER_COMMAND_MEMSIZE_BUFFER				(const char*)"memsize_buffer"

// format memory
#define BOOTLOADER_COMMAND_FORMAT_INTMEM				(const char*)"format_intmem"

/*
 * Alias
 * used for better device recognition in human readable format (ASCII)
 */
#define BOOTLOADER_COMMAND_ALIAS						(const char*)"alias"

/*
 * BOOTLOADER REPORT
 * enable or disable text bootloader report
 */
#define BOOTLOADER_COMMAND_BOOTLOADER_REPORT			(const char*)"bootloader_report"

/*
 * AUTOBACKUP
 * enable or disable firmware autobackup feature
 */
#define BOOTLOADER_COMMAND_AUTOBACKUP					(const char*)"autobackup"

/*
 * CONFIGURED
 * manage if bootloader is configured
 */
#define BOOTLOADER_COMMAND_CONFIGURED					(const char*)"configured"


/****************************************************************
 *
 * END OF COMMANDS
 *
 ****************************************************************/

boot_cmd_t process_command(IntMem *intmem, char* cmd);

// HAL bootloader compatibility
#ifdef __cplusplus
}
#endif

#endif  /* DEVICEG2_BOOTLOADER_COMMANDS_H */
#endif /* defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER) */
