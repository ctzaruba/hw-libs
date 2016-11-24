/*
 * byzance_spi.h
 *
 *  Created on: 23. 11. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_DRIVERS_BYZANCESPI_H_
#define BYZANCE_DRIVERS_BYZANCESPI_H_

#include "mbed.h"



typedef enum : unsigned char {
	BYZ_SPI_BUSY = 0x00,
	BYZ_SPI_FREE = 0x01
} ByzSpiEnum_TypeDef;




class ByzanceSpi: public SPI{
	public:
		ByzanceSpi(PinName mosi, PinName miso, PinName sck);

		ByzSpiEnum_TypeDef 		take_lock(void);
		void					wait_for_free(void);
		ByzSpiEnum_TypeDef 		is_locked(void);
		void 					unlock(void);

	protected:
		bool _lock;
};






#endif /* BYZANCE_DRIVERS_BYZANCESPI_H_ */
