#ifndef HDLC_H_
#define HDLC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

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
#include "MbedCRC.h"

#define HDLC_FRAME_LENGTH	256

#define PFBIT	(1<<4)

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
} DST_SAP_t;

enum {
	// I-frame (information), ends with 0b0; bit7::5 N(R); bit 4 P/F; bit 1::3 = N(S)
	CONTROL_I		= 0b00000000,

	// S-frame (supervisory), ends with 0b01; bit7::5 N(R), bit 4 P/F; bit
	CONTROL_RR		= 0b00000001,
	CONTROL_RNR		= 0b00000101,
	// REJ, SREJ missing

	// U-frame (unnumbered), ends with 0b11; bit4 P/F
	CONTROL_SNRM	= 0b10000011,
	CONTROL_DISC	= 0b01000011,
	CONTROL_UA		= 0b01100011,
	CONTROL_DM		= 0b00001111,
	CONTROL_FRMR 	= 0b10000111,
	CONTROL_UI		= 0b00000011,
};

struct counters {
	uint8_t n_r;
	uint8_t n_s;
};

struct hdlc_header {
	uint8_t			addr_dest;
	uint8_t			addr_src;
	DST_SAP_t		protocol;
	uint8_t			control;
	counters		cnt;
};

/*
 * Based on https://os.mbed.com/users/bhepp/code/ait_link/
*/

struct hdlc_rx {
	uint8_t		data[HDLC_FRAME_LENGTH];
	uint32_t	len;
};

/**
 * @brief HDLC driver
 */
class HDLC{

	public:

		// HDLC Asynchronous framing
		// The frame boundary octet is 01111110, (7E in hexadecimal notation)
		const static uint8_t FRAME_BOUNDARY_OCTET = 0x7E;

		// A "control escape octet", has the bit sequence '01111101', (7D hexadecimal)
		const static uint8_t CONTROL_ESCAPE_OCTET = 0x7D;

		// If either of these two octets appears in the transmitted data, an escape octet is sent,
		// followed by the original data octet with bit 5 inverted
		const static uint8_t INVERT_OCTET = 0x20;

		// The frame check sequence (FCS) is a 16-bit CRC-CCITT
		const static uint16_t CRC16_CCITT_INIT_VAL	= 0xFFFF;
		const static uint16_t CRC16_CCITT_FINAL_VAL = 0xFFFF;

		HDLC(PinName TX, PinName RX, PinName dir);

		int init();

		int detach();

		~HDLC();

		/*
		 * @param	header	HDLC header to send
		 * @param	buff	buffer to send out (might be null pointer if there is just a header)
		 * @param	len		length of the buffer in bytes (might be 0 if there is just a header)
		 * @return	== 0	OK
		 * @return	!= 0	error code
		 */
		int	tx(hdlc_header* header, const uint8_t* buff, uint32_t len);

		/*
		 * @param	header	received HDLC header
		 * @param	buff	received data (might be null pointer if there is just a header)
		 * @param	len		length of the received buffer in bytes (might be 0 if there is just a header)
		 * @param	timeout	receive timeout in ms
		 * @return	== 0	OK
		 * @return	!= 0	error code
		 */
		int	rx(hdlc_header* header, uint8_t* buff, uint32_t *len, uint32_t timeout = 1000);

		/*
		 * Threre might be some messages in rx buffer
		 * throw them away
		 *
		 * @return number of erased messages
		 */
		int clear();

		void baud(int baud);

		void attach_msg_received(void (*function)(void));

		template<typename T>
		void attach_msg_recived(Callback<void(void)> func) {
			_msg_received_callback = callback(func);
		}

	private:

		void sendChar(uint8_t data);

		int create_hdlc_header(const hdlc_header* header, uint32_t data_len, uint8_t * head_out, uint32_t* len_out);

		void inputReceivedChar(uint8_t data);

		void received_char();

		int parse_control(uint8_t control);

	    char*	_buff_tx;
	    char*	_buff_rx;

		RawSerial*	_serial;
		DigitalOut	_dir;

		Callback<void(void)> _msg_received_callback;

		Mail<hdlc_rx, 4> _mail_box;

};
#endif /* HDLC_H_ */
