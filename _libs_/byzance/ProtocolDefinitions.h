/*
 * ProtocolDefinitions.h
 *
 *  Created on: 30. 6. 2016
 *      Author: Viktor
 */


#ifndef PROTOCOLDEFINITIONS_H_
#define PROTOCOLDEFINITIONS_H_

#define SDBG
#define SDBG_STATE_MACHINE


#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#define STM32_UUID ((uint32_t *)0x1FFF7A10)		// STM32F4 - RM0090.pdf
#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#define STM32_UUID ((uint32_t *)0x1FFFF7AC)		// STM32F0 - RM0091.pdf
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	#define STM32_UUID ((uint32_t *)0x1FFFF7AC)		// STM32F0 - RM0091.pdf
#else
	#error "Unknown target."
#endif



enum DataTypes { TYPE_USER_DATA = 1, TYPE_BINARY, TYPE_EXCHANGE_ID};



#endif	// PROTOCOLDEFINITIONS_H_
