#ifndef HDLC_H_
#define HDLC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

/*
 * Based on https://os.mbed.com/users/bhepp/code/ait_link/
*/

struct hdlc_rx {
	uint8_t data[32];
	uint8_t len;
};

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

		bool tx(const uint8_t* buff, int len);

		int rx(uint8_t* buff, int *len, uint32_t timeout = 200);

		HDLC(PinName TX, PinName RX, PinName dir);

		~HDLC();

		void baud(int baud);

		void attach_msg_received(void (*function)(void));

		template<typename T>
		void attach_msg_recived(Callback<void(void)> func) {
			_msg_received_callback = callback(func);
		}

	private:

		void sendChar(uint8_t data);

	    bool escape_character;

	    bool _receiving;
	    //bool _receiving_old;

		/*
		 * CRC can be computed here
		 * http://www.zorc.breitbandkatze.de/crc.html
		 *
		 * CRC order - 16
		 * CRC polynom - 1021
		 * Initial value FFFF
		 * Final XOR value FFFF
		 *
		 * reverse data bytes
		 * reverse CRC result before final XOR
		 *
		 * data sequence A0 09 FE 03 02 03 13 must be written with leading % as %A0%09%FE%03%02%03%13
		 *
		 * crc of this message is 2A84
		 */
		uint16_t crcCcittUpdate(uint16_t crc, uint8_t data);

		void inputReceivedChar(uint8_t data);

		void received_char();

	    uint8_t* receive_frame_buffer;

	    size_t		_frame_position;
	    // 16bit CRC sum for crcCcittUpdate
	    uint16_t	_frame_checksum;

	    uint32_t	_frame_counter;

		Serial		_serial;
		DigitalOut	_dir;

		int tmplen;

		Callback<void(void)> _msg_received_callback;

		Mail<hdlc_rx, 8> _mail_box;

};
#endif /* HDLC_H_ */
