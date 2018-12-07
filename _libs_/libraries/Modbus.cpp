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
int Modbus::tx(uint8_t addr, Modbus_func_t func, void* data, uint8_t len){

	uint8_t		mod_data[32];
	uint16_t	crc;

	memcpy(mod_data+0, &addr, 1);
	memcpy(mod_data+1, &func, 1);
	memcpy(mod_data+2, data, len);
	len+=2;

	// endianity already resolved
	crc = calc_crc(mod_data, len);

	memcpy(mod_data+len, &crc, 2);
	len+=2;

	for(int i = 0; i<len; i++){
		__TRACE("tx_byte[%d] = 0x%02X\n", i, mod_data[i]);
	}

	// set RS485 direction to send
	_dir = 1;

	// send payload
	for(int i = 0; i<len; i++){
		_serial.putc(mod_data[i]);
	}

	// without wait doesn't work
	ThisThread::sleep_for(5);

	// set RS485 direction to receive
	_dir = 0;

	return 0;
}

int Modbus::rx(uint8_t* addr, uint8_t* func, void* data, uint8_t* len, uint32_t timeout){

    osEvent evt = _mail_box.get(timeout);
    if (evt.status == osEventMail) {
        modbus_rx* rx = (modbus_rx*)evt.value.p;

    	for(int i = 0; i<rx->len; i++){
    		__TRACE("rx_byte[%d] = 0x%02X\n", i, rx->data[i]);
    	}

        uint16_t crc_calc = 0;
        uint16_t crc_rcvd = 0;

        __TRACE("rx_len = %d\n", rx->len);

        if(rx->len<3){

        	_mail_box.free(rx);

        	// invalid length
        	return -3;
        }

        // error codes are 0x81, 0x82, 0x83
        if(rx->data[1]&0x80){

        	int rc = 0;

        	// need to backup rc value, because it will be freed in the next step
        	rc = rx->data[2];

        	_mail_box.free(rx);

        	__WARNING("returning error code = %d\n", rc);

        	// exception code
        	return rc;
        }

        // last two bytes = CRC
        crc_calc = calc_crc(rx->data, rx->len-2);
        memcpy(&crc_rcvd, rx->data+(rx->len-2), 2);

        // crc ERROR
        if(crc_calc!=crc_rcvd){

            _mail_box.free(rx);

            __ERROR("CRC calc = 0x%04X, rcvd = 0x%04X\n", crc_calc, crc_rcvd);

            // crc error
            return -2;

        }

        // 1 byte addr + 1 byte func + 1 byte len info + 2 bytes CRC = 5 bytes overhead
        if(rx->data[2]!=(rx->len-5)){

        	_mail_box.free(rx);

        	// invalid length
            return -3;
        }

    	*addr = rx->data[0];
    	*func = rx->data[1];

    	*len = rx->data[2];
		memcpy(data, rx->data+3, rx->data[2]);

		_mail_box.free(rx);

		// OK
	   	return 0;

    }

    // nothing received in given timeout
    __ERROR("response timed out (t=%d ms)\n", timeout);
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

	// modbus must be waiting for the next char to finish the packet
	if(!_waiting){
		return;
	}

	// nothing received
	if(_tmp_rx.size()==0){
		return;
	}

	modbus_rx *packet = NULL;

	packet = _mail_box.calloc();

	// buffer full
	if(packet==NULL){
		return;
	}

	memcpy(packet->data, _tmp_rx.data(), _tmp_rx.size());

	packet->len = _tmp_rx.size();

	_mail_box.put(packet);

	_tmp_rx.clear();

	_waiting = 0;

}

