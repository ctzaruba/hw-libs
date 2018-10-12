#ifndef HDLC_LOGIC_H_
#define HDLC_LOGIC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#include "HDLC.h"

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

		int search_device(hdlc_slave* dev);

	private:

		int create_hdlc_frame(hdlc_header* header, uint8_t * data_in, int len_in, uint8_t * data_out, int* len_out);
  
		HDLC _hdlc_ll;

};
#endif /* HDLC_LOGIC_H_ */
