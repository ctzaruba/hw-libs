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
	_sending		= false;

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

	// start frame
	sendChar(FRAME_BOUNDARY_OCTET);


	// send data
	for(int i = 0; i<len; i++){
		sendChar(buff[i]);
	}

	//_sending = 1;

	//callback(this, &HDLC::sent_msg)

	//_serial.write((const uint8_t*)buff, (int)len, sent_msg);

	//Thread::wait(10000);

	// wait until data is flushed
	//while(_sending);

	// finish frame
	sendChar(FRAME_BOUNDARY_OCTET);

	// wait until data is flushed
	//while(_serial.writeable());
	wait_us(10);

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

void HDLC::sent_msg(int events){
	UNUSED(events);

	//_sending = false;

}

int HDLC::rx(hdlc_header* header, uint8_t* data, int *len, uint32_t timeout){

	__TRACE("framepos = %d\n", _frame_position);
	__TRACE("framecnt = %d\n", _frame_counter);

	osEvent evt = _mail_box.get(timeout);
	if (evt.status == osEventMail) {
		hdlc_rx* rx = (hdlc_rx*)evt.value.p;

    	//uint16_t fcs = CRC16_CCITT_INIT_VAL;

    	for(int i = 0; i<rx->len; i++){
    		__TRACE("hdlc_rx[%d] = 0x%02X\n", i, rx->data[i]);
    	}

    	__TRACE("rx->len = %d\n", rx->len);

    	uint32_t fcs = 0;
    	uint32_t hcs = 0;
    	MbedCRC<POLY_16BIT_CCITT, 16> ct(0xFFFF, 0xFFFF, true, true);
    	ct.compute((void *)rx->data, 7, &hcs);

    	uint16_t hcs_rx = (rx->data[8]<<8)|(rx->data[7]);
    	__TRACE("hcs_rx   = 0x%04X\n", hcs_rx);
    	__TRACE("hcs_calc = 0x%04X\n", hcs);

    	/*
    	// last two bytes are supposed to be FCS
    	uint16_t fcs_rx = (rx->data[rx->len-1]<<8)|(rx->data[rx->len-2]);

    	__TRACE("fcs_rx   = 0x%04X\n", fcs_rx);
    	__TRACE("fcs_calc = 0x%04X\n", fcs);
    	*/

    	// valid HCS
    	if(hcs_rx != hcs){

    		__ERROR("HCS check failed\n");

    		_mail_box.free(rx);

    		// receive OK
    		return -2;
    	}

    	/*
    	 * TODO: implement FCS check!!
    	 */

		// remove header from len
		rx->len-=11;

		// return data len
		*len = rx->len;

		header->addr_dest	= rx->data[2]>>1;
		header->addr_src	= rx->data[4]>>1;
		header->protocol	= (DST_SAP_t)(rx->data[3]>>1);
		header->control		= (Control_field_t)(rx->data[6]>>1);

		// copy data from end of header to begin of FCS
		memcpy(data, rx->data + 9, rx->len);

    	_mail_box.free(rx);

    	// receive OK
    	return 0;
	}

	// no msg to read
	return -1;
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

			packet = _mail_box.calloc(0);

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

