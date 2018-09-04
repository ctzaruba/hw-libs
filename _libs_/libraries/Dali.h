/*
 * Dali.h
 *
 *  Created on: 2. 2. 2018
 *      Author: martin
 */

#ifndef DALI_H_
#define DALI_H_
#include "mbed.h"

#define DALI_0 1
#define DALI_1 0

#define BROADCAST_DP	0b11111110
#define BROADCAST_C		0b11111111
#define ON_DP			0b11111110
#define OFF_DP			0b00000000
#define ON_C			0b00000101
#define OFF_C			0b00000000
#define QUERY_STATUS	0b10010000
#define RESET			0b00100000

#include "byzance_debug.h"
#include "ByzanceLogger.h"

/**
 * @brief Class to control DALI (Digital Addressable Lighting Interface) bus.
 *
 */
class Dali{
public:
	/**
	 * Dali constructor
	 *
	 * @param RX recieve pin
	 * @param TX transmit pin
	 *
	 */
	Dali(PinName RX, PinName TX);

	/**
	 * Send command to specific short or broadcast address.
	 *
	 * @param addr short/broadcast/group address
	 * @param command to send
	 */
	void send(uint8_t addr, uint8_t cmd);

	/**
	 * Receive reply after sending a command
	 *
	 * @param none
	 * @return response or -1 if failed
	 */
	int recieve();

	/**
	 * Init and assign short addresses.
	 */
	void init();

private:
	InterruptIn _rx_int;
	DigitalOut _out;
	bool _transmitting,_recieving;
	uint8_t _recv,_recv_cnt,_mask,_recv_bits;
	Timer _recv_timer;
	bool _last_state;
	uint8_t _recv_state;

	void _write_byte(uint8_t b);

	void _write_bit(bool bit);

	void _recv_bit(bool bit);

	void _recv_rise();

	void _recv_fall();

	void _split_add(long input, uint8_t &highbyte, uint8_t &middlebyte, uint8_t &lowbyte);


};


#endif /* DALI_H_ */
