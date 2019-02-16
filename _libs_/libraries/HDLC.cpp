#include "HDLC.h"

REGISTER_DEBUG(HDLC);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

HDLC::HDLC(PinName TX, PinName RX, PinName dir): _dir(dir){

	/*
	 * TODO: move mallocs to init, because constructor cannot have return value
	 */
	_serial = new RawSerial(TX, RX);
	if(_serial == NULL){
		return;
	}

	_serial->baud(921600);

	_buff_rx = (char*)malloc(HDLC_FRAME_LENGTH);
	if(_buff_rx == NULL){
		return;
	}

	_buff_tx = (char*)malloc(HDLC_FRAME_LENGTH);
	if(_buff_tx == NULL){
		return;
	}

	// low	- receive
	// high - send
	_dir = 0;

	// at first init buffers and than attach rx isr
	_serial->attach(callback(this, &HDLC::received_char), Serial::RxIrq);
}

int HDLC::init(){

}

HDLC::~HDLC(){
	delete[] _buff_rx;
	delete[] _buff_tx;
}


void HDLC::baud(int baud){
	_serial->baud(baud);
}

int HDLC::tx(hdlc_header* header, const uint8_t* buff, uint32_t len) {

	int tx_len = 0;
	int rc = 0;

	// check data length
	if (len > HDLC_FRAME_LENGTH) {
		__ERROR("data too big\n");
		return -1;
	}

	// create header
	uint8_t		head_buff[16];
	uint32_t	head_len = 0;

	// enable PFBIT by default (pass communication token to device)
	header->control |= PFBIT;

	create_hdlc_header(header, len, head_buff, &head_len);
	__INFO("tx head len = %d, data len = %d\n", head_len, len);

	parse_control(header->control);

	__INFO("parse passed\n");

	// check header + data lenght
	if ((head_len + len) > HDLC_FRAME_LENGTH) {
		__ERROR("data too big\n");
		return -35;
	}

	// packet contains data
	if(len){
		// copy header
		memcpy(_buff_tx, head_buff, head_len);
		tx_len += head_len;

		// copy data
		memcpy(_buff_tx+tx_len, buff, len);
		tx_len += len;

		// calculated FCS
		uint32_t buff_cs;
		MbedCRC<POLY_16BIT_CCITT, 16> ct(CRC16_CCITT_INIT_VAL, CRC16_CCITT_FINAL_VAL, true, true);
		ct.compute((void *)_buff_tx, tx_len, &buff_cs);

		// add FCS (with MSB and LSB swapped) to the end
		_buff_tx[tx_len+0] = low(buff_cs);
		_buff_tx[tx_len+1] = high(buff_cs);
		tx_len+=2;

		__TRACE("tx = %d\n", tx_len);
	}

	__INFO("writing...\n");

	_dir = 1;

	// start frame
	sendChar(FRAME_BOUNDARY_OCTET);

	// no data -> send just header
	if(!len){

		// send header
		for(uint32_t i = 0; i<head_len; i++){
			sendChar(head_buff[i]);
		}

	// data present -> send header, data and FCS
	} else {

		for(int i = 0; i < tx_len; i++){
			sendChar(_buff_tx[i]);
		}
	}

	// finish frame
	sendChar(FRAME_BOUNDARY_OCTET);

	// wait until data is flushed
	//while(_serial.writeable()); doesn't work properly
	wait_us(12);

	_dir = 0;

	__TRACE("data sent\n");

	return 0;
}

int HDLC::rx(hdlc_header* header, uint8_t* data, uint32_t *len, uint32_t timeout){

	__TRACE("start\n");

	osEvent evt = _mail_box.get(timeout);

	// no msg to read
	if (evt.status != osEventMail) {
		__WARNING("no msg to read\n");
		return -10;
	}

	__TRACE("msg to read\n");

	hdlc_rx* rx = (hdlc_rx*)evt.value.p;

	// NOTE: start and end bytes are already removed from received frame

	__DEBUG("new rx data, len = %d B\n", rx->len);

	for(uint32_t i = 0; i<rx->len; i++){
		__TRACE("hdlc_rx[%d] = 0x%02X\n", i, rx->data[i]);
	}

	// minimum header len is 7 bytes + 2 bytes of HCS (header checksum)
	if(rx->len<9){
		*len = 0;
		data = NULL;


		__ERROR("invalid header frame, minimum size is 9 bytes, this takes %d B\n", rx->len);

		for(uint32_t i = 0; i<rx->len; i++){
			__ERROR("hdlc_rx[%d] = 0x%02X\n", i, rx->data[i]);
		}

		_mail_box.free(rx);

		return -1;
	}

	// frame consisting of head + data + FCS (frame checksum) must be 9 + 1 + 2 bytes long
	if((rx->len>9) && (rx->len<12)){
		*len = 0;
		data = NULL;

		__ERROR("invalid data frame, minimum size is 12 bytes, received = %d\n", rx->len);

		_mail_box.free(rx);

		return -2;
	}

	// calculate HCS
	uint32_t hcs_calc = 0;
	MbedCRC<POLY_16BIT_CCITT, 16> ct(CRC16_CCITT_INIT_VAL, CRC16_CCITT_FINAL_VAL, true, true);
	ct.compute((void *)rx->data, 7, &hcs_calc);

	uint16_t hcs_rcvd = (rx->data[8]<<8)|(rx->data[7]);
	__TRACE("hcs_rx   = 0x%04X\n", hcs_rcvd);
	__TRACE("hcs_calc = 0x%04X\n", hcs_calc);

	// check HCS
	if(hcs_rcvd != hcs_calc){
		*len = 0;
		data = NULL;

		__ERROR("HCS error (rcvd = 0x%04X, calc = 0x%04X)\n", hcs_rcvd, hcs_calc);

		_mail_box.free(rx);

		return -3;
	}

	rx->len-=9;
	*len = rx->len;

	/*
	 * Header verified -> prepare header data
	 */
	header->addr_dest	= rx->data[2]>>1;
	header->addr_src	= rx->data[4]>>1;
	header->protocol	= (DST_SAP_t)(rx->data[3]>>1);
	header->control		= rx->data[6]; // control isn't shifted

	// show debug info
	parse_control(header->control);

	// disable PFBIT in rcvd header
	header->control &= ~PFBIT;

	/*
	 *  clear N(R) and/or N(s)
	 */

	// lowest bit = 0b0 -> I-frame
	if((header->control&0x01) == 0x00){

		// clear both, nothing remains
		header->control = 0x00;

	// lowest two bits = 0b01 -> S-frame
	} else if((header->control&0x03) == 0x01){

		// clear both, nothing remains
		header->control &= 0b00001111;

	// lowest two bits = 0b01 -> U-frame
	} else if((header->control&0x03) == 0x03){

		__DEBUG("U-frame\n");

		header->control &= 0b11101111;

	}

	__TRACE("control field resolved\n");

	// there are at least 3 bytes remaining (1 byte of data + 2 bytes of FCS) -> frame contains data
	if(rx->len<3){

		*len = 0;
		data = NULL;

		__TRACE("no data rcvd (data len = %d)\n", rx->len);

		_mail_box.free(rx);

		return 0;
	}

	uint16_t fcs_rcvd = (rx->data[rx->len+9-1]<<8)|(rx->data[rx->len+9-2]);
	uint32_t fcs_calc = 0;

	MbedCRC<POLY_16BIT_CCITT, 16> poly_fcs(CRC16_CCITT_INIT_VAL, CRC16_CCITT_FINAL_VAL, true, true);
	poly_fcs.compute((void *)rx->data, rx->len+9-2, &fcs_calc);

	__TRACE("fcs_rcvd = 0x%04X\n", fcs_rcvd);
	__TRACE("fcs_calc = 0x%04X\n", fcs_calc);

	// check FCS
	if(fcs_rcvd != fcs_calc){
		__ERROR("FCS error (rcvd = 0x%04X, calc = 0x%04X), rx len = %d\n", fcs_rcvd, fcs_calc, rx->len);
		*len = 0;
		data = NULL;
		_mail_box.free(rx);
		return -4;
	}

	__TRACE("data packet found\n");

	// remove FCS from len
	rx->len-=2;
	*len = rx->len;

	__TRACE("data len = %d\n", rx->len);

	// copy data from end of header to begin of FCS
	memcpy(data, rx->data + 9, rx->len);

	// receive OK
	_mail_box.free(rx);

	__TRACE("returning 0\n");


	/*
	 * Throw away any other rx messages (if any)
	 */



	return 0;

}

int HDLC::clear(){

	int count = 0;

	osEvent evt;

	hdlc_rx* rx;

	while(!_mail_box.empty()){

		evt = _mail_box.get(0);

		// no msg to read
		if (evt.status != osEventMail) {
			__ERROR("no other msg to read, evt = %d\n", evt.status);
			return 0;
		}

		rx = (hdlc_rx*)evt.value.p;
		__ERROR("unexpected msg, len = %d\n", rx->len);

		for(uint32_t i = 0; i<rx->len; i++){
			__TRACE("data[%d] = 0x%02X\n", i, rx->data[i]);
		}

		_mail_box.free(rx);

		count++;

	}

	return count;
}

void HDLC::sendChar(uint8_t data){

	// wait while serial is not writeable
	while(!_serial->writeable());

	_serial->putc(data);

	// wait while serial is not writeable
	while(!_serial->writeable());

}

void HDLC::received_char(){

	static char c = 0;

	__disable_irq();

	do{
		c = _serial->getc();
		inputReceivedChar(c);
	} while(_serial->readable());

	__enable_irq();

}

int HDLC::create_hdlc_header(const hdlc_header* header, uint32_t data_len, uint8_t* head_out, uint32_t* len_out){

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

	// add N(S) counter (if any)
	head_out[6] |= header->cnt.n_s<<5;

	// calc header check sequence (HCS)
	uint32_t hcs = 0;
	MbedCRC<POLY_16BIT_CCITT, 16> ct(0xFFFF, 0xFFFF, true, true);
	ct.compute((void *)head_out, 7, &hcs);

	// add CRC to data
	head_out[7] = low(hcs);
	head_out[8] = high(hcs);

	for(int i = 0; i<9; i++){
		__TRACE("header[%d] = 0x%02X\n", i, head_out[i]);
	}

	__TRACE("=== tx header CRC = 0x%04X\n", hcs);

	// length of header is always 9 bytes
	*len_out = 9;

	return 0;
}

/* Function to find valid HDLC frame from incoming data */
void HDLC::inputReceivedChar(uint8_t data){

	/*
	 * NOTE: THIS IS AN INTERRUPT
	 * LOGGER DOESN'T WORK HERE
	 */
    static uint32_t	_frame_position;

	hdlc_rx *packet = NULL;


	// end of flag
	if (data == FRAME_BOUNDARY_OCTET) {

		if(_frame_position>2) {

			packet = _mail_box.calloc(0);
			if(packet == NULL){
				_frame_position = 0;
				return;
			}

			memcpy(packet->data, _buff_rx, _frame_position);

			packet->len = _frame_position;

			osStatus rc;
			rc = _mail_box.put(packet);
			if(rc!=osOK){
				_frame_position = 0;
				return;
			}

			// notify user
			if(_msg_received_callback){
				_msg_received_callback.call();
			}

		}

		_frame_position = 0;
		return;
	}

	// buffer overflow
	if(_frame_position>=HDLC_FRAME_LENGTH){
		_frame_position = 0;
	}

	_buff_rx[_frame_position] = data;

	_frame_position++;

}

void HDLC::attach_msg_received(void (*function)(void)) {
	HDLC::_msg_received_callback = callback(function);
}

int HDLC::parse_control(uint8_t control){

	// lowest bit = 0b0 -> I-frame
	if((control&0x01) == 0x00){

		__DEBUG("I-frame\n");
		__DEBUG("N(R) = %d\n", (control&0xE0)>>5); // bit 7::5
		__DEBUG("N(S) = %d\n", (control&0x0E)>>1); // bit 3::1

	// lowest two bits = 0b01 -> S-frame
	} else if((control&0x03) == 0x01){

		__DEBUG("S-frame\n");
		__DEBUG("N(R) = %d\n", (control&0xE0)>>5); // bit 7::5

		if((control&0x0F) == CONTROL_RR){
			__DEBUG("CONTROL_RR\n");
		} else if((control&0x0F) == CONTROL_RNR){
			__DEBUG("CONTROL_RNR\n");
		}

	// lowest two bits = 0b01 -> U-frame
	} else if((control&0x03) == 0x03){

		__DEBUG("U-frame\n");

		// ignore PFBIT & parse

		if((control&(~PFBIT)) == CONTROL_SNRM){
			__DEBUG("CONTROL_SNRM\n");
		}

		if((control&(~PFBIT)) == CONTROL_DISC){
			__DEBUG("CONTROL_DISC\n");
		}

		if((control&(~PFBIT)) == CONTROL_UA){
			__DEBUG("CONTROL_UA\n");
		}

		if((control&(~PFBIT)) == CONTROL_DM){
			__DEBUG("CONTROL_DM\n");
		}

		if((control&(~PFBIT)) == CONTROL_FRMR){
			__DEBUG("CONTROL_FRMR\n");
		}

		if((control&(~PFBIT)) == CONTROL_UI){
			__DEBUG("CONTROL_UI\n");
		}
	}

	// every frame type has P/F bit
	__DEBUG("P/F  = %d\n", (control&PFBIT)>>4); // bit 4

	return 0;

}
