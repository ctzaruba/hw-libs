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
   SerialPckt::SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, ProtocolTimeout *tout, PinName dir) : Serial(tx, rx){
        ByzanceLogger::debug("[SerialPckt] Constructor.\n");

        Serial::baud(uiBaudrate);
        Serial::attach(this, &SerialPckt::isr, Serial::RxIrq);
        pTout = tout;
        _dir = new DigitalOut(dir, RS485_RX);         // Pin Rx/Tx pro rs485

        IO_BYTE(iopin = new DigitalOut(X01, 0);)    // Debug pin
    }


	/**
	 * Funkce pro odesilani dat (packetu) pres dane rozhrani.
	 * Tx ISR je problematicke.. featura seriovky writeable se nehodi, protoze hlasi volnou seriovku o jeden byte drive.
	 *
	 * @param pcData	Pointer na data (Byty), ktera maji byt odeslana.
	 * @param uiLength	Delka odesilanych dat (v Bytech)
	 */
	void SerialPckt::send_pckt(uint8_t * pcData, uint16_t uiLength) {
		_dir->write(RS485_TX);
#if defined(TARGET_BYZANCE_YODAG2)
		//event_callback_t pom;
		//Serial::write((const uint8_t *)pcData, (int)uiLength, (const event_callback_t &)pom);
		for (uint16_t i = 0; i < uiLength; i++){
			Serial::putc((int)pcData[i]);
			while(Serial::writeable() == 0){};
		}
#else
		Serial::write(pcData, (size_t) uiLength);
#endif
		wait_us(130);
		_dir->write(RS485_RX);
	}



	void SerialPckt::clear_isr_buffer(void){
		// Oznacim pckt za prazdny a muzu sbirat dalsi data.
		_uBasePckt.clear();

		for (uint8_t var = 0; var < 5; var++) {
			IO_CLEAN(iopin->write(1));
			IO_CLEAN(iopin->write(0));
		}
	}


	/**
	 * Vyzvednu si data znak po znaku ze seriovky.
	 */
	void SerialPckt::isr(void){
		IO_BYTE(iopin->write(1);)
		// Vyzvednu znak a tim smazu HW ISR flag.
		if(_uBasePckt.add_byte(Serial::getc()) == 1){

			// Packet si ulozim.
			sPckt.NewBuffPtrISR->add(_uBasePckt.get_pckt());

			// Oznacim pckt za prazdny a muzu sbirat dalsi data.
			_uBasePckt.clear();

			// XXX Bylo to dole pod podminkou a cas se aktualizoval co byte.
			// Device to ale casove nedava (@ 230400 Baud/s), read_ms zabere 11us
			pTout->lRxTout = pTout->read_ms();
		}
		IO_BYTE(iopin->write(0);)
	}











