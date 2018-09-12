#include "Modbus.h"

REGISTER_DEBUG(Modbus);

Modbus::Modbus(PinName TX, PinName RX, PinName dir): _serial(TX, RX), _dir(dir){

	_serial.attach(callback(this, &Modbus::received_char), Serial::RxIrq);

	_serial.baud(9600);

	// 8 bit, even parity, 1 stop bit
	_serial.format(8, SerialBase::Even, 1);

	// low	- receive
	// high - send
	_dir = 0;
}

void Modbus::baud(int baud){
	_serial.baud(baud);
}

/*
 * http://www.modbus.org/docs/Modbus_over_serial_line_V1_02.pdf
 * page 13; 2.5.1.1 MODBUS Message RTU Framing
 */
int Modbus::transfer(uint8_t addr, Modbus_Func_t func, void* data, int len){

	uint8_t mod_data[32];

	memcpy(mod_data+0, &addr, 1);
	memcpy(mod_data+1, &func, 1);
	memcpy(mod_data+2, data, len);

	for(int i = 0; i<len; i++){
		little_to_big_endian((uint16_t*)(mod_data+2)+i*2, len);
	}

	uint16_t crc;

	// endianity already resolved
	crc = calc_crc(mod_data, len+2);

	memcpy(mod_data+2+len, &crc, 2);

	for(int i = 0; i<len+2+2; i++){
		__TRACE("byte[%d] = 0x%02X\n", i, mod_data[i]);
	}

	// set RS485 direction to send
	_dir = 1;

	// send payload
	for(int i = 0; i<(len+2+2); i++){
		_serial.putc(mod_data[i]);
	}

	// without wait doesn't work
	Thread::wait(5);

	// set RS485 direction to receive
	_dir = 0;

	return 0;
}

int Modbus::read(uint8_t* data, int *len, uint32_t timeout){

    osEvent evt = _mail_box.get(timeout);
    if (evt.status == osEventMail) {
        modbus_rx* rx = (modbus_rx*)evt.value.p;

        memcpy(data, rx->data, rx->len);

        *len = rx->len;

        _mail_box.free(rx);

    	return 0;
    }

    return -1;

}

uint16_t Modbus::calc_crc(uint8_t* buf, int len){

	uint16_t crc = 0xFFFF;

    for (int pos = 0; pos < len; pos++) {
        crc ^= (uint16_t)buf[pos];			// XOR byte into least sig. byte of crc

        for (int i = 8; i != 0; i--) {		// Loop over each bit
            if ((crc & 0x0001) != 0) {		// If the LSB is set
                crc >>= 1;					// Shift right and XOR 0xA001
                crc ^= 0xA001;
            } else {						// Else LSB is not set
                crc >>= 1;					// Just shift right
            }
        }
    }
    // Note, this number has low and high bytes swapped, so use it accordingly (or swap bytes)
    return crc;
}

void Modbus::little_to_big_endian(uint16_t *data, int len){

	uint16_t tmp;

	for(int i = 0; i< len; i++){

		// grab original MSB
		tmp = data[i]&0xFF00;

		// move original LSB to MSB position
		data[i]<<=8;

		// move original MSB to LSB position
		tmp>>=8;

		// stick new MSB + LSB to single byte
		data[i]|=tmp;
	}

}

void Modbus::received_char(){

	_waiting = 0;

	static char c = 0;

	while(_serial.readable()){
		c = _serial.getc();
		_tmp_rx += c;
	}

	_waiting = 1;

	// 1 byte takes 1ms @ 9600 baud
	// we need to check status after 3.5 bytes -> approx 4ms
    _timeout.attach(callback(this, &Modbus::timeout_callback), 0.004);
}

void Modbus::timeout_callback(){

	if(_waiting){
		//cnt++;

		//__TRACE("string received\n");
		modbus_rx *packet = NULL;

		packet = _mail_box.alloc();

		/*
		for(uint32_t i = 0; i<32; i++){
			packet->data[i] = i;
		}
		*/
		memcpy(packet->data, _tmp_rx.data(), _tmp_rx.size());

		packet->len = _tmp_rx.size();

		_mail_box.put(packet);

		_tmp_rx.clear();

		_waiting = 0;
	}

}

/*
void Modbus::get_cnt(){

	for(uint32_t i = 0; i<_tmp_rx.size(); i++){
		__TRACE("rx = 0x%02X\n", _tmp_rx.at(i));
	}

	_tmp_rx.clear();

}
*/

