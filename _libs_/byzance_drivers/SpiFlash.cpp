#include "SpiFlash.h"

// TODO: add bootloader - interface bootloader_print
REGISTER_DEBUG(SpiFlash);

SpiFlash::SpiFlash(ByzanceSpi * byz_spi, PinName cs, uint32_t frequency) : _flash_cs(cs) {

	__TRACE("start\n");

	_flash_spi = byz_spi;
	/*
	 Mode	Pol		Phase
	 0		0		0
	 1		0		1
	 2		1		0
	 3		1		1
	 */
	_flash_spi->format(8, 0);

	_flash_cs = 1;
	_flash_spi->frequency(frequency);

	_transaction_busy = 0;

	__TRACE("end\n");

}

void SpiFlash::get_jedec_id(char *manID, char *memType, char *memCap) {

	SPI_LOCK;

	__TRACE("start\n");

	char b1, b2, b3;

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_RDID);
	b1 = _flash_spi->write(0x00);
	b2 = _flash_spi->write(0x00);
	b3 = _flash_spi->write(0x00);
	_flash_cs = 1;

	*manID = b1;
	*memType = b2;
	*memCap = b3;

	__TRACE("manid=0x%02X\n", b1);
	__TRACE("memtype=0x%02X\n", b2);
	__TRACE("memcap=0x%02X\n", b3);

	__TRACE("end\n");

	SPI_UNLOCK;
}

void SpiFlash::read(int address, char *buffer, int length) {

	__TRACE("read: start\n");

	SPI_LOCK;

	__TRACE("locked\n");

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_READ);
	_flash_spi->write(address >> 16);
	_flash_spi->write(address >> 8);
	_flash_spi->write(address);

	__TRACE("read: cmd sent\n");

#if SPIFLASH_ASYNC_READ

	int rc = 0;

	// async transfer

	_transaction_busy = 1;

	//@return Zero if the transfer has started, or -1 if SPI peripheral is busy
	rc = _flash_spi->transfer((char*)NULL, (int)0, (char*)buffer, (int)length, callback(this, &SpiFlash::_done));
	if(rc){
		__ERROR("read transfer error\n");
	}

	while(_transaction_busy){
		RTOS_WAIT;
	}
#else

	// synchronous write
	for (int i = 0; i < length; i++) {
		buffer[i] = _flash_spi->write(0x00);
	}

#endif

	_flash_cs = 1;

	__TRACE("done\n");

	SPI_UNLOCK;
}

void SpiFlash::write(int address, char *buffer, int length, bool block) {

	SPI_LOCK;

	__TRACE("start\n");

	// request write permission (set WEL - write enable latch)
	set_write_enable(true);

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_PP);
	_flash_spi->write(address >> 16);
	_flash_spi->write(address >> 8);
	_flash_spi->write(address);

#if SPIFLASH_ASYNC_WRITE

	int rc = 0;

	// new asynchronous API
	_transaction_busy = 1;
	_flash_spi->transfer((char*)buffer, (int)length, (char*)NULL, (int)0, callback(this, &SpiFlash::_done));
	if(rc){
		__ERROR("write transfer error\n");
	}

	while(_transaction_busy){
		RTOS_WAIT;
	}
#else

	// todo: stálo by za to přepsat pomocí asynchronního API MBED
	for (int i = 0; i < length; i++) {
		_flash_spi->write(buffer[i]);
	}

#endif


	_flash_cs = 1;

	// wait to finish chip write
	if (block) {
		while (chip_is_busy()){
			RTOS_WAIT;
		}
	}

	// permission is disabled automatically by chip (reset WEL)
	// just for sure
	set_write_enable(false);

	__TRACE("done\n");

	SPI_UNLOCK;

}

void SpiFlash::erase_subsector(int address, bool block) {

	SPI_LOCK;

	__TRACE("start\n");

	// request write permission (set WEL - write enable latch)
	set_write_enable(true);

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_SSE);
	_flash_spi->write(address >> 16);
	_flash_spi->write(address >> 8);
	_flash_spi->write(address);

	_flash_cs = 1;

	if (block) {
		while (chip_is_busy()){
			RTOS_WAIT;
		}
	}

	// permission is disabled automatically by chip (reset WEL)
	// just for sure
	set_write_enable(false);

	__TRACE("done\n");

	SPI_UNLOCK;

}

void SpiFlash::erase_sector(int address, bool block) {

	SPI_LOCK;

	__TRACE("start\n");

	// request write permission (set WEL - write enable latch)
	set_write_enable(true);

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_SE);
	_flash_spi->write(address >> 16);
	_flash_spi->write(address >> 8);
	_flash_spi->write(address);

	_flash_cs = 1;

	if (block){
		while (chip_is_busy()){
			RTOS_WAIT;
		}
	}

	// permission is disabled automatically by chip (reset WEL)
	// just for sure
	set_write_enable(false);

	__TRACE("done\n");

	SPI_UNLOCK;

}

void SpiFlash::erase_chip(bool block) {

	SPI_LOCK;

	__TRACE("start\n");

	// request write permission (set WEL - write enable latch)
	set_write_enable(true);

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_BE);
	_flash_cs = 1;

	// wait until chip finishes write
	if (block) {
		while (chip_is_busy()){
			RTOS_WAIT;
		}
	}

	// permission is disabled automatically by chip (reset WEL)
	// just for sure
	set_write_enable(false);

	SPI_UNLOCK;

}

void SpiFlash::set_write_enable(bool enable) {

	SPI_LOCK;

	__TRACE("start\n");

	_flash_cs = 0;
	if (enable) {
		_flash_spi->write(SPIFLASH_WREN);
		__TRACE("setting write enable\n");
	} else {
		_flash_spi->write(SPIFLASH_WRDI);
		__TRACE("setting write disable\n");
	}
	_flash_cs = 1;

	__TRACE("done\n");

	SPI_UNLOCK;
}

bool SpiFlash::chip_is_busy(void) {
	char retval = _get_status();
	retval = retval & 0x01;
	return retval;
}


char SpiFlash::_get_status(void) {

	SPI_LOCK;

	_flash_cs = 0;
	_flash_spi->write(SPIFLASH_RDSR);

	char retval = _flash_spi->write(0);
	_flash_cs = 1;

	SPI_UNLOCK;
	return retval;
}

void SpiFlash::_done(int event){
	UNUSED(event);
	_transaction_busy = 0;
}
