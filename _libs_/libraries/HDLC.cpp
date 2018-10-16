#include "HDLC.h"
#include "sample_request_sml.h"

REGISTER_DEBUG(HDLC);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

HDLC::HDLC(PinName TX, PinName RX, PinName dir): _serial(TX, RX), _dir(dir){

	_serial.attach(callback(this, &HDLC::received_char), Serial::RxIrq);

	_serial.baud(921600);

	receive_frame_buffer = new uint8_t[HDLC_FRAME_LENGTH+1];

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
int HDLC::tx(hdlc_header* header, const uint8_t* buff, int len) {

	char* test;
	int test_len = 0;

	uint8_t fcs_l = 0;
	uint8_t fcs_h = 0;

	// check data
	if (len > HDLC_FRAME_LENGTH) {
		return -1;
	}

	// create header
	uint8_t head_buff[32];
	int head_len = 0;

	create_hdlc_header(header, len, head_buff, &head_len);
	__ERROR("tx head len = %d\n", head_len);
	__ERROR("tx data len = %d\n", len);

	if(len){
		test = (char*)malloc(256);
		if(test == NULL){
			__ERROR("MALLOC FAILED\n");
			while(1);
		}

		memcpy(test, head_buff, head_len);
		test_len += head_len;

		memcpy(test+test_len, buff, len);
		test_len += len;

		uint32_t buff_cs;

		MbedCRC<POLY_16BIT_CCITT, 16> ct0(0xFFFF, 0xFFFF, true, true);
		ct0.compute((void *)test, test_len, &buff_cs);

		fcs_l = low(buff_cs);
		fcs_h = high(buff_cs);

		__ERROR("BUFF_CS = 0x%04X\n", buff_cs);
		__ERROR("BUFF_CS[0] = 0x%02X\n", fcs_l);
		__ERROR("BUFF_CS[1] = 0x%02X\n", fcs_h);

		__ERROR("test_len = %d\n", test_len);

		test[test_len+0] = fcs_l;
		test[test_len+1] = fcs_h;
		test_len+=2;

		/*
		for(uint32_t i = 0; i < test_len; i++){
			if(test[i] == sample_request_sml[i+1]){
				__ERROR("BUFF_CS[%03d] OK (0x%02X)\n", i, test[i]);
			} else {
				__ERROR("BUFF_CS[%03d] ERROR (0x%02X vs 0x%02X)\n", i, test[i], sample_request_sml[i+1]);
			}
		}
		*/
	}

	_dir = 1;

	// start frame
	sendChar(FRAME_BOUNDARY_OCTET);

	// send data with header (if any)
	if(len){

		for(uint32_t i = 0; i < test_len; i++){
			sendChar(test[i]);
		}

		/*
		for(int i = 0; i<len; i++){
			sendChar(buff[i]);
		}

		uint32_t head_cs;
		uint32_t final_cs;

		MbedCRC<POLY_16BIT_CCITT, 16> ct1(0xFFFF, 0x0000, true, true);
		ct1.compute((void *)head_buff, head_len, &head_cs);

		MbedCRC<POLY_16BIT_CCITT, 16> ct2(head_cs, 0xFFFF, true, true);
		ct2.compute((void *)buff, len, &final_cs);

		__ERROR("final_cs = 0x%04X", final_cs);

		sendChar(fcs_l); // fake CRC
		sendChar(fcs_h); // fake CRC
		*/
	} else {
		// send header
		for(int i = 0; i<head_len; i++){
			sendChar(head_buff[i]);
		}
	}

	// finish frame
	sendChar(FRAME_BOUNDARY_OCTET);

	// wait until data is flushed
	//while(_serial.writeable());
	wait_us(10);

	_dir = 0;

	__ERROR("data sent\n");

	return true;
}

int HDLC::rx(hdlc_header* header, uint8_t* data, int *len, uint32_t timeout){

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

void HDLC::sendChar(uint8_t data){
	//__ERROR("0x%02X\n", data);

	_serial.putc(data);

}

/*
uint16_t HDLC::crcCcittUpdate(uint16_t crc, uint8_t data){

	uint16_t res = 0;

	data ^= (uint16_t)(low(crc));
	data ^= (uint16_t)(data << 4);

	res = ((((uint16_t)(data << 8)) | high(crc) ) ^ ((uint8_t)(data >> 4))) ^ ((uint16_t)(data << 3));

	return res;

}
*/

void HDLC::received_char(){

	static char c = 0;

	do{
		c = _serial.getc();
		inputReceivedChar(c);
	} while(_serial.readable());

}

int HDLC::create_hdlc_header(const hdlc_header* header, int data_len, uint8_t* head_out, int* len_out){

	// frame format
	head_out[0] = 0xA0;				// not implemented properly yet
	head_out[1] = data_len + 9;		// not implemented properly yet

	if(data_len){
		head_out[1]+=2; // add FCS at the end if there is any data
	}

	// address
	head_out[2] = (header->addr_dest	<< 1);
	head_out[3] = (header->protocol		<< 1) | 0x01;
	head_out[4] = (header->addr_src		<< 1);
	head_out[5] = (header->protocol		<< 1) | 0x01;

	head_out[6] =  header->control;

	// calc header check sequence (HCS)
	uint32_t hcs = 0;
	MbedCRC<POLY_16BIT_CCITT, 16> ct(0xFFFF, 0xFFFF, true, true);
	ct.compute((void *)head_out, 7, &hcs);

	// add CRC to data
	head_out[7] = low(hcs);
	head_out[8] = high(hcs);

	for(int i = 0; i<9; i++){
		__ERROR("header[%d] = 0x%02X\n", i, head_out[i]);
	}

	__ERROR("=== tx header CRC = 0x%04X\n", hcs);

	// length of header is always 9 bytes
	*len_out = 9;

	return 0;
}

/* Function to find valid HDLC frame from incoming data */
void HDLC::inputReceivedChar(uint8_t data){

    static bool		_receiving;

    static size_t	_frame_position;

	// end of flag
	if (data == FRAME_BOUNDARY_OCTET) {

		// receiving in progress -> end byte
		if(_receiving){

			// allocate packet in memory

			hdlc_rx *packet = NULL;

			packet = _mail_box.calloc(0);

			memcpy(packet->data, receive_frame_buffer, _frame_position);

			packet->len = _frame_position;

			_mail_box.put(packet);

			_frame_position = 0;

			_receiving = false;

			// notify user
			if(_msg_received_callback){
				_msg_received_callback.call();
			}

		// receiving not in progress -> start byte
		} else {
			_receiving = true;
		}

		return;
	}

	receive_frame_buffer[_frame_position] = data;

	_frame_position++;
}

void HDLC::attach_msg_received(void (*function)(void)) {
	HDLC::_msg_received_callback = callback(function);
}

