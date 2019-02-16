#ifndef LOGAREX_H_
#define LOGAREX_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#include "HDLC.h"

#include "smllib_types.h"
#include "SMLEncoder.h"
#include "SMLParser.h"

/*
 * Based on https://github.com/dom3141/LMN_Communication_Example
*/

#define HDLC_ADDR_BROADCAST	0x7F
#define HDLC_ADDR_SMGW		0x01

#define LOGAREX_BUFF_SIZE	256
#define LOGAREX_BIN_SIZE	256

#define LOGAREX_MAX_FAIL_TRIES	5

// struct received after broadcast
struct hdlc_slave {
	uint8_t addr;
	uint8_t slot;
	uint8_t lmn_subsc[14];
	uint8_t sensor_id[14];
	uint8_t reserved[2];
};

// upper struct
struct hdlc_obj {
	hdlc_slave	info;
	uint32_t	error_tx;
	uint32_t	error_rx;
	uint32_t	error_parse;
	uint32_t	failcounter;
	counters	cnt;
	bool		connected;
};

struct cosem_obj {
	uint8_t	obis[6];
	uint8_t	class_id[2];
	uint8_t	class_ver;
};

/**
 * @brief Logarex electrometer driver
 */
class Logarex{

	public:

		Logarex(PinName TX, PinName RX, PinName dir);
		~Logarex();

		/*
		 * @return <0 - search error (probably no device responded)
		 * @return =0 - no new device found (just the old ones from previous run)
		 * @return >0 - number of new devices
		 */
		int search_device();

		int send_request(uint8_t index, cosem_obj* req, void* response, uint32_t* len, uint8_t *type);

		int clear();

		int get_counter(uint8_t* val);
		int get_addr(uint8_t index, uint8_t* val);
		int get_slot(uint8_t index, uint8_t* val);
		int get_lmn_subs(uint8_t index, uint8_t* val);
		int get_sensor_id(uint8_t index, uint8_t* val);

		int get_error_tx(uint8_t index, uint32_t* val);
		int get_error_rx(uint8_t index, uint32_t* val);
		int get_error_parse(uint8_t index, uint32_t* val);

		/*
		 * How many subsequent queries failed
		 * if more than specified failed, electrometer is considered disconnected
		 */
		int get_failcounter(uint8_t index, uint32_t* val);

		bool is_connected(uint8_t index);

		/** TODO add brief
	     *
	     * TODO add long description
	     *
	     * @param bool
	     *
	     */
		static void attach_disconnected(void (*function)(uint8_t index));

		/** TODO add brief
	     *
	     * TODO add long description
	     *
	     * @param bool
	     *
	     */
	    template<typename T>
		static void attach_disconnected(T *object, void (T::*member)(uint8_t index)) {
	    	_callback_disconnected.attach(object, member);
		}

	private:

		int create_request(cosem_obj* req, char* server_id, int server_id_len, SML_Encode_Binary_Result* res);

		int parse_response(uint8_t* buff_in, void* response, uint32_t* len, uint8_t* type);

		int query(uint8_t index, hdlc_header* head_tx, const uint8_t* buff_tx, uint32_t len_tx, hdlc_header* head_rx, uint8_t* buff_rx, uint32_t* len_rx);

		uint8_t	_device_counter;
  
		HDLC* _hdlc;

		uint8_t* _buff_tx;
		uint8_t* _buff_rx;

		SML_Encode_Binary_Result _sml_request;

		hdlc_obj	_list[8];

	    static Callback<void(uint8_t)>		_callback_disconnected;

};
#endif /* LOGAREX_H_ */
