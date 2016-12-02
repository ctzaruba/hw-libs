#include "ByzanceSpi.h"
#include "RTOS.h"


ByzanceSpi::ByzanceSpi(PinName mosi, PinName miso, PinName sck) : SPI(mosi, miso, sck){
//	_lock = false;
};

/*
ByzSpiEnum_TypeDef ByzanceSpi::take_lock(void){
	// Je to obsazene? Ano..
	if(_lock){
		return BYZ_SPI_BUSY;
	}

	// Bylo volno, zabiram.
	_lock = true;
	return BYZ_SPI_FREE;
}


void ByzanceSpi::wait_for_free(void){
	while(take_lock() == BYZ_SPI_BUSY){
		Thread::wait(1);
	}
}

void ByzanceSpi::unlock(void){
	_lock = false;
}


ByzSpiEnum_TypeDef ByzanceSpi::is_locked(void){
	if(_lock){
		return BYZ_SPI_BUSY;
	}else{
		return BYZ_SPI_FREE;
	}
}*/

/*
int ByzanceSpi::write(int data){
	return SPI::write(data);
}*/

