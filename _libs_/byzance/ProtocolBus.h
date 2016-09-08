/*
 * ProtocolBus.h
 *
 *  Created on: 29. 8. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLBUS_H_
#define BYZANCE_PROTOCOLBUS_H_

#ifdef OBSOLETE_BUS

#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"
#include "DevList.h"
#include "MqttBuffer.h"


class ProtocolBus{
protected:
	#if defined(TARGET_BYZANCE_YODAG2)
		SerialProtocol 			*_p_bus_rs485;
		WirelessProtocol		*_p_bus_wrls;

		DevList					*_p_dev_list;

		int16_t 				_s_my_short_id;
		DigitalIn				*_bus_de;
		MqttBuffer 				*_protocol_mqtt_buffer;



	#elif defined(TARGET_BYZANCE_BUSKITG2)
		SerialProtocol 			*_p_bus_rs485;

		int16_t 				_s_my_short_id;
		DigitalIn				*_bus_de;
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		WirelessProtocol		*_p_bus_wrls;

		int16_t 				_s_my_short_id;
	#endif



public:
	ProtocolBus(ExtMem ** _extmem);
	void run();


	void send_data(uint8_t * pucData, uint32_t ulLength, uint16_t usShortID);
	void send_data(message_struct * msg);
#if defined(TARGET_BYZANCE_YODAG2)
	void send_bin(uint32_t uiLength, uint16_t usShortID);
	DevList * get_dev_list(void);
#endif


#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
	bool is_connected(void);
#endif


	uint8_t * get_rx_data(void);
	uint32_t get_rx_data_len(void);
	uint8_t get_rx_flag(void);
	void clear_rx_flag(void);
	uint16_t get_src_short_id(void);
	uint16_t get_my_short_id(void);


	void attach_rx_finished(void (*pfCb)(void));
    void attach_tx_finished(void (*pfCb)(void));
    void attach_rx_long_data(void (*pfCb)(void));
    void attach_rx_long_data_part(void (*pfCb)(void));
    void attach_overflow(void (*pfCb)(void));

    void attach_tx_failed(void (*pfCb)(void));

	#if defined(TARGET_BYZANCE_YODAG2)
    void attach_new_device_found(void (*pfCb)(char *));
    #elif defined(TARGET_BYZANCE_BUSKITG2)
    void attach_connection_change(void (*pfCb)(int16_t));
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
    void attach_connection_change(void (*pfCb)(int16_t));
	#endif

};

#endif
#endif /* BYZANCE_PROTOCOLBUS_H_ */
