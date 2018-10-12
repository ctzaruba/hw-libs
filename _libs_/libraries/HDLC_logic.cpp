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

int HDLC_logic::search_device(){

	uint8_t buff_in[128];
	int len_in = 0;

	hdlc_header header;
	header.addr_dest	= HDLC_ADDR_BROADCAST;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_TLS_SML_COSEM;
	header.control		= CONTROL_UI;

	// send broadcast header with no data
	_hdlc_ll.tx(&header, NULL, 0);

	// receive response, which should be struct with device informations
	hdlc_header	header_rx;

	int rc = 0;
	rc = _hdlc_ll.rx(&header_rx, buff_in, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	if(len_in!=sizeof(hdlc_slave)){
		__ERROR("invalid RX data size = %d\n", len_in);
	} else {
		__ERROR("rx data size OK = %d\n", len_in);
	}

	for(uint32_t i = 0; i < len_in; i++){
		__ERROR("rx data = 0x%02X\n", buff_in[i]);
	}

	__ERROR("rx header addr_dest = 0x%02X\n", header_rx.addr_dest);
	__ERROR("rx header addr_src  = 0x%02X\n", header_rx.addr_src);
	__ERROR("rx header protocol  = 0x%02X\n", header_rx.protocol);
	__ERROR("rx header control   = 0x%02X\n", header_rx.control);

	memcpy(&_device, buff_in, sizeof(hdlc_slave));

	__ERROR("found device with addr = 0x%02X\n", _device.addr);

	return 0;

}

int HDLC_logic::request_device(){

	uint8_t buff_in[128];
	int len_in = 0;

	hdlc_header header;
	header.addr_dest	= _device.addr;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_SYM_HDLC;
	header.control		= CONTROL_DISC; 	// disconnect (cancel all previous communication)

	_hdlc_ll.tx(&header, NULL, 0);

	// receive response, which should be struct with device informations
	hdlc_header	header_rx;

	int rc = 0;
	rc = _hdlc_ll.rx(&header_rx, buff_in, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

}



