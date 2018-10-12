#include "HDLC_logic.h"
#include "MbedCRC.h"

REGISTER_DEBUG(HDLC_logic);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

HDLC_logic::HDLC_logic(PinName TX, PinName RX, PinName dir): _hdlc_ll(TX, RX, dir){
              	
}

HDLC_logic::~HDLC_logic(){
}

int HDLC_logic::search_device(hdlc_slave* dev){

	uint8_t buff[32];
	int len = 0;

	uint8_t buff_out[128];
	int len_out = 0;

	uint8_t buff_in[128];
	int len_in = 0;


	hdlc_header header;
	header.addr_dest	= HDLC_ADDR_BROADCAST;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_TLS_SML_COSEM;
	header.control		= CONTROL_UI;

	create_hdlc_frame(&header, buff, len, buff_out, &len_out);

	__ERROR("frame len = %d\n", len_out);

	_hdlc_ll.tx(buff_out, len_out);

	/*
	 * receive data
	 */

	hdlc_header	header_rx;

	int rc = 0;
	rc = _hdlc_ll.rx(&header_rx, buff_in, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	__ERROR("rx len = %d\n", len_in);

	for(uint32_t i = 0; i < len_in; i++){
		__ERROR("rx data = 0x%02X\n", buff_in[i]);
	}

	__ERROR("header addr_dest = 0x%02X\n", header_rx.addr_dest);
	__ERROR("header addr_src  = 0x%02X\n", header_rx.addr_src);
	__ERROR("header protocol  = 0x%02X\n", header_rx.protocol);
	__ERROR("header control   = 0x%02X\n", header_rx.control);

	// mask received data with hdlc_slave struct
	hdlc_slave* p_device;
	p_device = (hdlc_slave*)&buff_in;

	__ERROR("found device with addr = 0x%02X\n", p_device->addr);

	return 0;

}

int HDLC_logic::create_hdlc_frame(hdlc_header* header, uint8_t * data_in, int len_in, uint8_t* data_out, int* len_out){

	// frame format
	data_out[0] = 0xA0;			// not implemented properly yet
	data_out[1] = len_in + 9;	// not implemented properly yet

	// address
	data_out[2] = (header->addr_dest	<< 1);
	data_out[3] = (header->protocol		<< 1) | 0x01;
	data_out[4] = (header->addr_src		<< 1);
	data_out[5] = (header->protocol		<< 1) | 0x01;

	data_out[6] =  header->control;

	// calc header check sequence (HCS)
	uint32_t hcs = 0;
	MbedCRC<POLY_16BIT_CCITT, 16> ct(0xFFFF, 0xFFFF, true, true);
	ct.compute((void *)data_out, 7, &hcs);

	// add CRC to data
	data_out[7] = low(hcs);
	data_out[8] = high(hcs);

	for(int i = 0; i<9; i++){
		__ERROR("data[%d] = 0x%02X\n", i, data_out[i]);
	}

	__ERROR("=== MBED CRC = 0x%04X\n", hcs);

	*len_out = len_in + 9;

	return 0;
}

