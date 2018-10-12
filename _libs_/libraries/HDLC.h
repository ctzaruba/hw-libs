#ifndef HDLC_H_
#define HDLC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#define PFBIT	(1<<4)
#define PBIT	(1<<4)
#define FBIT	(1<<4)

typedef enum {
	DST_SAP_NO_CONNECTION	= 0x00,
	DST_SAP_TLS_SML_COSEM	= 0x01,
	DST_SAP_TLS				= 0x02,
	DST_SAP_SML_COSEM		= 0x03,
	DST_SAP_SML_EDL			= 0x04,
	DST_SAP_SML_SYM			= 0x05,
	DST_SAP_SYM_HDLC		= 0x06,
	DST_SAP_TLS_SML_EDL		= 0x07,
	DST_SAP_TLS_SML_SYM		= 0x08
	//SELECTOR_ERROR = 0xFF
} DST_SAP_t;

typedef enum {
	CONTROL_I		= 0b00000000 | PFBIT,	// dyn,       xxxx xxx0
	CONTROL_RR		= 0b00000001 | PFBIT,	// dyn, 0x01  xxxx 0001
	CONTROL_RNR		= 0b00000101 | PFBIT,	// dyn, 0x05  xxxx 0101
	CONTROL_SNRM	= 0b10000011 | PBIT,	// stat, 0x93 100x 0011
	CONTROL_DISC	= 0b01000011 | PBIT,	// stat, 0x53 010x 0011
	CONTROL_UA		= 0b01100011 | FBIT,	// stat, 0x73 011x 0011
	CONTROL_DM		= 0b00001111 | FBIT,	// stat, 0x0F 000x 1111
	CONTROL_FRMR 	= 0b10000111 | FBIT,	// 0x7	      100x 0111
	CONTROL_UI		= 0b00000011 | PFBIT,	// stat, 0x13 000x 0011
	//CONTROL_FORMAT_ERROR = 0xFF
} Control_field_t;

struct hdlc_header {
	uint8_t			addr_dest;
	uint8_t			addr_src;
	DST_SAP_t		protocol;
	Control_field_t	control;
};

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

		int	rx(hdlc_header* header, uint8_t* buff, int *len, uint32_t timeout = 200);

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

		static void sent_msg(int events);

	    bool escape_character;

	    bool _receiving;

	    bool _sending;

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

		event_callback_t call;

};
#endif /* HDLC_H_ */
