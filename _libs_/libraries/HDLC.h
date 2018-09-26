#ifndef HDLC_H_
#define HDLC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

/*
 * Based on https://os.mbed.com/users/bhepp/code/ait_link/
 */


/**
 * @brief HDLC driver
 */
class HDLC{

	public:

		/* HDLC Asynchronous framing */
		/* The frame boundary octet is 01111110, (7E in hexadecimal notation) */
		const static uint8_t FRAME_BOUNDARY_OCTET = 0x7E;

		/* A "control escape octet", has the bit sequence '01111101', (7D hexadecimal) */
		const static uint8_t CONTROL_ESCAPE_OCTET = 0x7D;

		/* If either of these two octets appears in the transmitted data, an escape octet is sent, */
		/* followed by the original data octet with bit 5 inverted */
		const static uint8_t INVERT_OCTET = 0x20;

		/* The frame check sequence (FCS) is a 16-bit CRC-CCITT */
		/* AVR Libc CRC function is _crc_ccitt_update() */
		/* Corresponding CRC function in Qt (www.qt.io) is qChecksum() */
		const static uint16_t CRC16_CCITT_INIT_VAL = 0xFFFF;

		bool sendFrame(const uint8_t* frame_buffer, size_t frame_length);

		HDLC(PinName TX, PinName RX, PinName dir);

		void baud(int baud);

	private:

		void sendChar(uint8_t data);

		uint16_t crcCcittUpdate(uint16_t crc, uint8_t data);

		void received_char();

		Serial		_serial;
		DigitalOut	_dir;

};
#endif /* HDLC_H_ */
