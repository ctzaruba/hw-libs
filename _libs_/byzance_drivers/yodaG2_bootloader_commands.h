#ifndef YODAG2_BOOTLOADER_COMMANDS_H
#define YODAG2_BOOTLOADER_COMMANDS_H

#include "mbed.h"
#include "extmem.h"
#include "extmem_config.h"

typedef enum
{
	BOOTLOADER_COMMAND_OK		= 0x00, // vsechno v pohode
	BOOTLOADER_COMMAND_ERROR	= 0x01
} Bootloader_Command_t;

Bootloader_Command_t process_command(ExtMem *extmem, char* command);

#endif  /*  YODAG2_BOOTLOADER_COMMANDS_H */
