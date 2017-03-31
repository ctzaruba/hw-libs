#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "SerialPckt.h"

//DigitalOut ser_testpin(X00);

DigitalOut measure_pin(X02);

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
	SERIAL_PCKT_TRACE("[SerialPckt] Constructor begin.\n");

	// must be divided into 3 steps
	// when baud is initialised directly in Serial constructor
	// following attach stucks MCU if serial is under heavy load of Rx data
	_serial = new Serial(tx, rx);
	_serial->attach(callback(this, &SerialPckt::isr), Serial::RxIrq);
	_serial->baud(uiBaudrate);

	_rx_timer.start();

	_dir 			= 	new DigitalOut(dir, RS485_RX);  	// Pin Rx/Tx pro rs485

	_buff_working = 0;

	SERIAL_PCKT_TRACE("[SerialPckt] Constructor end\n");
}

/**
 * Funkce pro odesilani dat (packetu) pres dane rozhrani.
 * Tx ISR je problematicke.. featura seriovky writeable se nehodi, protoze hlasi volnou seriovku o jeden byte drive.
 *
 * @param data	Pointer na data (Byty), ktera maji byt odeslana.
 * @param len	Delka odesilanych dat (v Bytech)
 * @return - positive number: number of successfully written bytes
 *         - negative number: error code
 *
 */
int SerialPckt::send_pckt(uint8_t *data, uint16_t len, uint32_t timeout) {

	SERIAL_PCKT_INFO("[SerialPckt] send_pckt: begin\n");

	if(timeout){
		SERIAL_PCKT_DEBUG("[SerialPckt] send_pckt: writeable timeout = %d\n", timeout);

		Countdown c;
		c.countdown_ms(timeout);

		while(writeable(100) == false){
			Thread::wait(1);
			if(c.expired()){
				SERIAL_PCKT_WARNING("[SerialPckt] send_pckt: writeable timeout expired\n");
				return -1;
			}
		}

		SERIAL_PCKT_DEBUG("[SerialPckt] send_pckt: writeable timeout OK\n");
	}

	_dir->write(RS485_TX);

	SERIAL_PCKT_INFO("[SerialPckt] send_pckt: sending data\n");

	for (uint16_t i = 0; i < len; i++){
		_serial->putc(data[i]);
		// todo: myslím si, že se následující řádek může vyhodit
		while(_serial->writeable() == 0){};
		//_tx_timer.reset();
	}
	wait_us(500);
	_dir->write(RS485_RX);

	SERIAL_PCKT_TRACE("[SerialPckt] send_pckt: data sent, returning %d\n", len);

	return len;

}

bool SerialPckt::is_ready(void){
	SERIAL_PCKT_ERROR("[SerialPckt][ERR] is_ready - implementovat\n\n\n");
	// todo [WirelessPckt][ERR] is_ready - implementova

	return true;
}




/**
 * Vyzvednu si data znak po znaku ze seriovky.
 */

/*
 * Při baud 115200 trvá obsluha ISR 37us s timerem
 */
void SerialPckt::isr(void){

	measure_pin = 1;

	int time = _rx_timer.read_us();

	// there is a gap between chars bigger than 1 char -> new packet

	// abs(6000) is filter because there was some timer glitch
	// which sometimes returned numbers around +-65580
	if((time>100)&&(abs(time)<60000)){

		// buffer of previous packet is not empty -> there was an error on bus
		if(_buff_borys[_buff_working].size()){
			_buff_borys[_buff_working].clear();

			// callback for higher layer
			if(_data_error){
				_data_error.call(time);
			}
		}
	}

	static char c;
	// sežere to 32us
	c = _serial->getc();

	//c='A';



	// zápis sežere 4-5us
	// double buffer
	if(_buff_borys[_buff_working].add_byte(c)){
		_buff_working = !_buff_working;
		_buff_borys[_buff_working].clear();

		// callback for higher layer
		if(_data_ready){
			_data_ready.call();
		}
	}

	_rx_timer.reset();

	measure_pin = 0;

}

/**
 * Is interface writable?
 *
 * @param	how much time has passed since last received byte (in us)
 * @return	- true==writable
 * 			- false=busy
 *
 */
bool SerialPckt::writeable(uint32_t timeout_us){

	SERIAL_PCKT_TRACE("[SerialPckt] writeable begin (timeout=%d)\n", timeout_us);

	// period of 1 byte including start and stop bit @115200 is 86.81 us
	if(timeout_us>(uint32_t)_rx_timer.read_us()){
		SERIAL_PCKT_WARNING("[SerialPckt] writeable returning false (requested timeout=%d, real=%d)\n", timeout_us, _rx_timer.read_us());
		return false;
	}

	SERIAL_PCKT_TRACE("[SerialPckt] writeable returning true\n");
	return true;

}

int SerialPckt::rcvd_packet(uint8_t *data, uint16_t len){

	memcpy(data, _buff_borys[!_buff_working].get_pckt(), len);
	_buff_borys[!_buff_working].clear();

	return len;
}

/*
 * Data ready callback
 */
void SerialPckt::attach_data_ready(void (*function)(void)) {
	_data_ready.attach(function);
}

void SerialPckt::attach_data_ready(ProtocolBase *object, void (ProtocolBase::*member)(void)){
	_data_ready.attach(object, member);
}

/*
 * Data error callback
 */
void SerialPckt::attach_data_error(void (*function)(int)) {
	_data_error.attach(function);
}

void SerialPckt::attach_data_error(ProtocolBase *object, void (ProtocolBase::*member)(int)){
	_data_error.attach(object, member);
}

#endif








