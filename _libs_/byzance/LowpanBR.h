/*
 * LowpanBR.h
 *
 *  Created on: 16. 5. 2017
 *      Author: martin
 */

#ifndef SOURCE_LOWPANBR_H_
#define SOURCE_LOWPANBR_H_

#include "mbed.h"
#include "eventOS_event.h"
#include "mac_api.h"
#include "sw_mac.h"
#include "net_rpl.h"
#include "rf_wrapper.h"
#include "socket_api.h"
#include "eventOS_event_timer.h"
#include <string>
#include "MqttBuffer.h"¨
#include "eth_arch.h"
//#include "byzance.h"

/** Default configuration of Border Router */

const uint8_t pana_key[16]={0xcf, 0xce, 0xcd, 0xcc, 0xcb, 0xca, 0xc9, 0xc8, 0xc7, 0xc6, 0xc5, 0xc4, 0xc3, 0xc2, 0xc1, 0xc0};
const net_link_layer_psk_security_info_s psk_key_info ={
		0x01,
		{0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf}
};

const uint8_t gp16_address_suffix[6] = {0x00, 0x00, 0x00, 0xff, 0xfe, 0x00};

const channel_list_s chan_list = {
		CHANNEL_PAGE_2,
		1<<1
};
#define UDP_DATA_PORT 61112
#define UDP_SERVICE_PORT 61111
/** end of default configuration of Border Router */


/* State of BR*/
typedef enum BR_state{
	BR_NOT_INITIASED,
	BR_READY,
	BR_WAITING_FOR_INIT,
	BR_BOOTSTRAP_FAILED
};



class LowpanBR{
public:
	static void init();
	static void send_msg(message_struct *msg);
	static void set_rx_callback(void (*function)(const message_struct * msg));

protected:
	static Callback<void(const message_struct *)> _rx_callback;
	static void _data_io_cb(void *ev);
	static void _service_io_cb(void *ev);
	static BR_state _state;
	static int8_t _lowpanif;
	static int8_t _br_tasklet_id;

	static void _init(arm_event_s *event);
	static void _parse_nwk_event(arm_event_s *event);
	static int8_t _rf_interface_init();
	static void _lowpan_init();
	void _backhaul_driver_init(void (*backhaul_driver_status_cb)(uint8_t, int8_t));
	LowpanBR();

};



#endif /* SOURCE_LOWPANBR_H_ */
