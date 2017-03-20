#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "SerialPckt.h"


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
	   _serial->attach(this, &SerialPckt::isr);
	   // _serial->attach(&isr);

	   _writeable_cnt = 0;

		_writeable_timer = new Timer();
		_writeable_timer->start();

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
	 */
   	uint8_t SerialPckt::send_pckt(uint8_t * pcData, uint16_t uiLength) {
		_dir->write(RS485_TX);

		// TODO: tu by mela byt podminka, ze ceka, dokud je writeable==true

		for (uint16_t i = 0; i < uiLength; i++){
			_serial->putc((int)pcData[i]);
			while(_serial->writeable() == 0){};
		}
		wait_us(150);
		_dir->write(RS485_RX);
		return 0;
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

	bool SerialPckt::writeable(){

		// neptal jsem se uz WRITEABLE_TIMEOUT_BUS milisekund a zaroven _writeable_cnt nebyl za celou dobu nastaven
		// -> sbernice je free -> tzn. je writeable
		if((!_writeable_cnt)&&(_writeable_timer->read_ms()>WRITEABLE_TIMEOUT_BUS)){
			_writeable_timer->reset();
			return 1;
		}

		return 0;

	}









#endif








