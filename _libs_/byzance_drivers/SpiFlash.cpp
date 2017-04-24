#if defined (TARGET_BYZANCE_YODAG2)

#if !defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#include "rtos.h"
#endif
#include "SpiFlash.h"


SpiFlash::SpiFlash(ByzanceSpi * byz_spi, PinName cs, uint32_t frequency) :
	flash_cs(cs) {
	flash_spi = byz_spi;
	/*
	 Mode	Pol		Phase
	 0		0		0
	 1		0		1
	 2		1		0
	 3		1		1
	 */
	flash_spi->format(8, 0);

	flash_cs = 1;
	flash_spi->frequency(frequency);
}

void SpiFlash::get_jedec_id(char *manID, char *memType, char *memCap) {
	char b1, b2, b3;


	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));
	flash_cs = 0;
	flash_spi->write(SPIFLASH_RDID);
	b1 = flash_spi->write(0x00);
	b2 = flash_spi->write(0x00);
	b3 = flash_spi->write(0x00);
	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());

	*manID = b1;
	*memType = b2;
	*memCap = b3;
}

void SpiFlash::read(int address, char *buffer, int length) {
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	flash_spi->write(SPIFLASH_READ);
	flash_spi->write(address >> 16);
	flash_spi->write(address >> 8);
	flash_spi->write(address);

	// todo: stálo by za to přepsat pomocí asynchronního API MBED
	for (int i = 0; i < length; i++) {
		buffer[i] = flash_spi->write(0x00);
	}
	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());
}

void SpiFlash::write(int address, char *buffer, int length, bool block) {
	set_write_enable(true);
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	flash_spi->write(SPIFLASH_PP);
	flash_spi->write(address >> 16);
	flash_spi->write(address >> 8);
	flash_spi->write(address);

	// todo: stálo by za to přepsat pomocí asynchronního API MBED
	for (int i = 0; i < length; i++) {
		flash_spi->write(buffer[i]);
	}
	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());

	if (block) {
		while (is_busy()){
			//Thread::yield();
		}
	}
	set_write_enable(false);

}

void SpiFlash::erase_subsector(int address, bool block) {
	set_write_enable(true);
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	flash_spi->write(SPIFLASH_SSE);
	flash_spi->write(address >> 16);
	flash_spi->write(address >> 8);
	flash_spi->write(address);

	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());

	if (block) {
		while (is_busy()){
			//Thread::yield();
		}
	}
	set_write_enable(false);

}

void SpiFlash::erase_sector(int address, bool block) {
	set_write_enable(true);
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	flash_spi->write(SPIFLASH_SE);
	flash_spi->write(address >> 16);
	flash_spi->write(address >> 8);
	flash_spi->write(address);

	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());

	if (block){
		while (is_busy()){
			//Thread::yield();
		}
	}
	set_write_enable(false);

}

void SpiFlash::erase_chip(bool block) {
	set_write_enable(true);
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	flash_spi->write(SPIFLASH_BE);
	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());

	if (block) {
		while (is_busy()){
			//Thread::yield();
		}
	}
	set_write_enable(false);

}

void SpiFlash::set_write_enable(bool enable) {
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	if (enable) {
		flash_spi->write(SPIFLASH_WREN);
	} else {
		flash_spi->write(SPIFLASH_WRDI);
	}
	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());
}

char SpiFlash::get_status(void) {
	RTOS_SPI(flash_spi->_mutex.lock(osWaitForever));;
	flash_cs = 0;
	flash_spi->write(SPIFLASH_RDSR);

	char retval = flash_spi->write(0);
	flash_cs = 1;
	RTOS_SPI(flash_spi->_mutex.unlock());
	return retval;
}

bool SpiFlash::is_busy(void) {
	char retval = get_status();
	retval = retval & 0x01;
	return retval;
}

#endif
