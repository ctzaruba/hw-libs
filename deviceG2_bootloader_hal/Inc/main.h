#ifndef MAIN_H
#define MAIN_H

#include "stm32f0xx_hal.h"
#include "deviceG2_leds.h"
#include "deviceG2_btn.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "DeviceG2_binary_routines.h"
#include "deviceG2_bootloader_commands.h"
#include "deviceG2_bootloader_defaults.h"
#include "build_datetime.h"
// va_args for pc_printf
#include <stdarg.h>

//#include <string>

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void jump(void);
void Error_Handler(void);
void bootloader_end();
void pc_printf(const char* format, ...);

void init_uart1(void);
void receive_char(uint8_t c);
void command_mode();
//void set_of_commands();

#endif /* MAIN_H */
