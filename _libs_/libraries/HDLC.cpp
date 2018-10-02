#include "HDLC.h"

REGISTER_DEBUG(HDLC);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

#define MAX_FRAME_LENGTH 128

HDLC::HDLC(PinName TX, PinName RX, PinName dir): _serial(TX, RX), _dir(dir){

	_serial.attach(callback(this, &HDLC::received_char), Serial::RxIrq);

	_serial.baud(921600);

	receive_frame_buffer = new uint8_t[MAX_FRAME_LENGTH+1];

	escape_character = false;

	tmplen = 0;

	_receiving 		= false;

	_frame_counter = 0;

	// low	- receive
	// high - send
	_dir = 0;
}

HDLC::~HDLC(){
	delete[] receive_frame_buffer;
}


void HDLC::baud(int baud){
	_serial.baud(baud);
}

/* Wrap given data in HDLC frame and send it out byte at a time*/
bool HDLC::tx(const uint8_t* buff, int len) {

	_dir = 1;

	if (len > MAX_FRAME_LENGTH) {
		_dir = 0;
		return false;
	}

	uint8_t data;
	uint16_t fcs = CRC16_CCITT_INIT_VAL;

	// start frame
	sendChar(FRAME_BOUNDARY_OCTET);

	// send data and calc CRC
	while (len){
		data = *buff++;
		fcs = crcCcittUpdate(fcs, data);
		if ((data == CONTROL_ESCAPE_OCTET) || (data == FRAME_BOUNDARY_OCTET)){
			sendChar(CONTROL_ESCAPE_OCTET);
			data ^= INVERT_OCTET;
		}
		sendChar(data);
		--len;
	}

	// negate CRC data!
	fcs = ~fcs;

	// send CRC
	data = low(fcs);
	if ((data == CONTROL_ESCAPE_OCTET) || (data == FRAME_BOUNDARY_OCTET)) {
		sendChar(CONTROL_ESCAPE_OCTET);
		data ^= INVERT_OCTET;
	}

	sendChar(data);
	data = high(fcs);

	if ((data == CONTROL_ESCAPE_OCTET) || (data == FRAME_BOUNDARY_OCTET)) {
		sendChar(CONTROL_ESCAPE_OCTET);
		data ^= INVERT_OCTET;
	}
	sendChar(data);

	// finish frame
	sendChar(FRAME_BOUNDARY_OCTET);

	//__TRACE("*******\n");

	//Thread::wait(10);
	_dir = 0;

	return true;
}

void HDLC::sendChar(uint8_t data){
	//__ERROR("0x%02X\n", data);

	_serial.putc(data);

}

uint16_t HDLC::crcCcittUpdate(uint16_t crc, uint8_t data){

	uint16_t res = 0;

	data ^= (uint16_t)(low(crc));
	data ^= (uint16_t)(data << 4);

	res = ((((uint16_t)(data << 8)) | high(crc) ) ^ ((uint8_t)(data >> 4))) ^ ((uint16_t)(data << 3));

	return res;

}

void HDLC::received_char(){

	static char c = 0;

	//while(_serial.readable()){
		c = _serial.getc();
		inputReceivedChar(c);
	//}

}

int HDLC::rx(uint8_t* buff, int *len, uint32_t timeout){

	__TRACE("framepos = %d\n", _frame_position);
	__TRACE("framecnt = %d\n", _frame_counter);

	osEvent evt = _mail_box.get(timeout);
	if (evt.status == osEventMail) {
		hdlc_rx* rx = (hdlc_rx*)evt.value.p;

    	uint16_t fcs = CRC16_CCITT_INIT_VAL;

    	for(int i = 0; i<rx->len-2; i++){
    		__TRACE("hdlc_rx[%d] = 0x%02X\n", i, rx->data[i]);
    		fcs = crcCcittUpdate(fcs, rx->data[i]);
    	}

    	fcs = ~fcs;
    	__TRACE("~fcs = 0x%04X\n", fcs);

    	// last two bytes are supposed to be CRC
    	uint16_t crc_rx = (rx->data[rx->len-1]<<8)|(rx->data[rx->len-2]);

    	__TRACE("crc_rx = 0x%04X\n", crc_rx);

    	// valid CRC
    	if(crc_rx == fcs){

    		// remove CRC from len
    		rx->len-=2;

    		// return data
    		*len = rx->len;
    		memcpy(buff, rx->data, rx->len);
    	}

    	_mail_box.free(rx);
	}

	return tmplen;
}

/* Function to find valid HDLC frame from incoming data */
void HDLC::inputReceivedChar(uint8_t data){

	tmplen++;

	// end of flag
	if (data == FRAME_BOUNDARY_OCTET) {

		// receiving in progress -> end byte
		if(_receiving){

			// allocate packet in memory

			hdlc_rx *packet = NULL;

			packet = _mail_box.calloc();

			memcpy(packet->data, receive_frame_buffer, _frame_position+1);

			packet->len = _frame_position;

			_mail_box.put(packet);

			// restart receiving and increment counters
			_frame_counter++;

			_frame_position = 0;

			_receiving = false;

			// notify user
			if(_msg_received_callback){
				_msg_received_callback.call();
			}

			return;

		// receiving not in progress -> start byte
		} else {
			_receiving = true;

			return;
		}
	}

	receive_frame_buffer[_frame_position] = data;

	_frame_position++;

	/*
	 * Frame overflow
	 */
	if (_frame_position >= MAX_FRAME_LENGTH) {
		_frame_position = 0;
	}

}

void HDLC::attach_msg_received(void (*function)(void)) {
	HDLC::_msg_received_callback = callback(function);
}

