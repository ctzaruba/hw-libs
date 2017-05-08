/*
 * byzance_spi.h
 *
 *  Created on: 23. 11. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_DRIVERS_BYZANCESPI_H_
#define BYZANCE_DRIVERS_BYZANCESPI_H_

#include "mbed.h"


#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) && \
	!defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#include <rtos.h>
	#include <Mutex.h>
	#define		RTOS_SPI(...);  	__VA_ARGS__;
#else
	#define		RTOS_SPI(...);		{}
#endif



typedef enum : unsigned char {
	BYZ_SPI_BUSY = 0x00,
	BYZ_SPI_FREE = 0x01
} ByzSpiEnum_TypeDef;




class ByzanceSpi: public SPI{
	public:
		ByzanceSpi(PinName mosi, PinName miso, PinName sck);
#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) && \
	!defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
		Mutex					_mutex;
#endif
};






#endif /* BYZANCE_DRIVERS_BYZANCESPI_H_ */
