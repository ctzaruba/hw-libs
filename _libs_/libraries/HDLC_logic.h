#ifndef HDLC_LOGIC_H_
#define HDLC_LOGIC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#include "HDLC.h"
#include "smllib_types.h"

#include "smllib_encode.h"
#include "smllib_parse.h"

/*
 * Based on https://github.com/dom3141/LMN_Communication_Example
*/

#define HDLC_ADDR_BROADCAST	0x7F
#define HDLC_ADDR_SMGW		0x01

struct hdlc_slave {
	uint8_t addr;
	uint8_t slot;
	uint8_t lmn_subsc[14];
	uint8_t sensor_id[14];
	uint8_t reserved[1];
};

/**
 * @brief HDLC upper layer (logic)
 */
class HDLC_logic{

	public:

		HDLC_logic(PinName TX, PinName RX, PinName dir);
		~HDLC_logic();

		int search_device();

		int request_device();

		int create_sml_request(SML_Encode_Binary_Result* res);

	private:

		hdlc_slave _device;
  
		HDLC _hdlc_ll;

		uint8_t* _buff;

};
#endif /* HDLC_LOGIC_H_ */
