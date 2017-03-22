#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "SerialPckt.h"


DigitalOut ser_testpin(X00);

/**
 * Konstruktor tridy.
 *
 * @param tx			Tx nozicka
 * @param rx			Rx nozicka
 * @param tout			Pointer na instanci rozsireneho casovace.
 * @param uiBaudrate	Baudova rychlost.
 * @param dir			Direction pin pro prepinani Rx/Tx u RS485.
 */
SerialPckt::SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir){
	//ByzanceLogger::debug("[SerialPckt] Constructor.\n");

	_serial = new Serial(tx, rx, uiBaudrate);
	//_serial->attach(this, &SerialPckt::isr, Serial::RxIrq);
	_serial->attach(callback(this, &SerialPckt::isr));
	// _serial->attach(&isr);


	// Yoda - volat ticker @ 1kHz: cpu load 5%, @ 10kHz cpu load 8%
	_writeable_ticker = new Ticker();
	_writeable_ticker->attach(callback(this, &SerialPckt::ticker_handler), float(TICKER_PERIOD_MS/10000.0));

	_writeable_cnt = 0;

	//Serial::attach(this, &SerialPckt::isr, Serial::RxIrq);
	_dir 			= 	new DigitalOut(dir, RS485_RX);  	// Pin Rx/Tx pro rs485
	_timeout 		= 	new ProtocolTimeout;				// Struktura pro timeouty
	_pckt_working	= 	new ProtocolBasePckt;				// Struktura pro WORKING pckt.
	_pckt_buffer 	= 	NULL;								// Pointer na buffer pro ukladani CELYCH PRIJATACH pcktu.

	_timeout->start();										// Pustim timeout timer.
}


void SerialPckt::attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc){
	if(pckt_buffer_loc == NULL){
		ByzanceLogger::debug("[SerialPckt] ERROR: pckt_buffer was NULL\n\n");
	}
	_pckt_buffer = pckt_buffer_loc;
}



/**
 * Funkce pro odesilani dat (packetu) pres dane rozhrani.
 * Tx ISR je problematicke.. featura seriovky writeable se nehodi, protoze hlasi volnou seriovku o jeden byte drive.
 *
 * @param pcData	Pointer na data (Byty), ktera maji byt odeslana.
 * @param uiLength	Delka odesilanych dat (v Bytech)
 * @return - positive number: number of successfully written bytes
 *         - negative number: error code
 *
 */
int SerialPckt::send_pckt(uint8_t * pcData, uint16_t uiLength, WritableTypeEnumTypeDef check_writeable) {

	if(check_writeable){
		uint16_t i = 0;

		/*
		 * proč se tady čeká na writeable?
		 * To by měla dělat
		 * 1) funkce nad send_packet, přičemž tato funkce by si to pro jistotu ověřila ještě jednou a jinak vyskočila
		 * 2) mělo by se to aspoň nechat ovládat parametrem "timeout" této funkce
		 */
		while(writeable(check_writeable) == false){
			wait_us(10);
			i++;

			if(i > 50){
				return -1;
			}
		}
	}

	_dir->write(RS485_TX);

	for (uint16_t i = 0; i < uiLength; i++){
		_serial->putc((int)pcData[i]);
		// todo: myslím si, že se následující řádek může vyhodit
		while(_serial->writeable() == 0){};
	}
	wait_us(150);
	_dir->write(RS485_RX);

	return uiLength;

}


/**
 * Vymaze ROZPRACOVANY pckt (dalsi prijaty bytu bude zacatek noveho pcktu).
 */
void SerialPckt::clear_working_pckt(void){
	_pckt_working->clear();
}

ProtocolTimeout * SerialPckt::get_timeout(void){
	return _timeout;
}

bool SerialPckt::is_ready(void){
	ByzanceLogger::error("[SerialPckt][ERR] is_ready - implementovat\n\n\n");
	// todo [WirelessPckt][ERR] is_ready - implementova

	return true;
}




/**
 * Vyzvednu si data znak po znaku ze seriovky.
 */
void SerialPckt::isr(void){
	//ByzanceLogger::error("X\n");

	_writeable_cnt++;

	// Vyzvednu znak a tim smazu HW ISR flag. Pokud vraci 1, working_pckt mam cely a predam ho do bufferu hotovych pcktu.
	if(_pckt_working->add_byte(_serial->getc()) == 1){

		// Packet si ulozim.
		_pckt_buffer->add(_pckt_working->get_pckt());

		// Oznacim working pckt za prazdny a muzu sbirat dalsi data.
		_pckt_working->clear();
	}
	// Device to ale casove nedava (@ 230400 Baud/s), read_ms zabere 11us


	// Poznamenam si cas posledniho prijmu BYTU.
	_timeout->save_last_received_time();
	_timeout->save_last_clean_time(_timeout->get_last_received_time());	// Kopii sem pres parametr (volani read_ms primo trva).

}

void SerialPckt::ticker_handler(){
	ser_testpin = 1;

	// shift left by 1 position
	_writeable_history <<= 1;

	if(_writeable_cnt){
		// set last bit
		_writeable_history |= 0b00000001;
	}
	_writeable_cnt = 0;

	/*
	uint32_t i = 0;
	for(i=0; i<100; i++);
	*/
	ser_testpin = 0;
}

/**
 * Is interface writable?
 *
 * @param none
 * @return	- true==writable
 * 			- false=busy
 *
 */
bool SerialPckt::writeable(WritableTypeEnumTypeDef type){
	switch(type){
		case WRITABLE_TYPE_DEF:
			// one of last WRITEABLE_TIMEOUT_BUS bits is set -> bus was used
			// TODO:bug; pokud chci napr. posledni 3 ms;
			// tak se to vymaskuje cislem 11 a tudiz se vezmou jenom posledni 2 ms
			if(_writeable_history & WRITEABLE_TIMEOUT_BUS){
				return false;
			}
			return true;
		case WRITABLE_TYPE_NOW:
			// check actuall situation
			if(_writeable_cnt != 0){
				return false;
			}
			return true;
		default:
			return true;
	}
}

#endif








