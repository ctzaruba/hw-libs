#ifndef MODBUS_H_
#define MODBUS_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#define MODBUS_DATA_SIZE	32

typedef enum {
	FUNCTION_READ_COILS 				= 01,
	FUNCTION_READ_DISCRETE_INPUTS		= 02,
	FUNCTION_READ_HOLDING_REGISTERS		= 03,
	FUNCTION_READ_INPUT_REGISTERS		= 04,
	FUNCTION_WRITE_SINGLE_COIL			= 05,
	FUNCTION_WRITE_SINGLE_REGISTER		= 06,
	FUNCTION_WRITE_MULTIPLE_COILS		= 15,
	FUNCTION_WRITE_MULTIPLE_REGISTERS	= 16
} Modbus_func_t;  

/*
 * page 48
 * http://www.modbus.org/docs/Modbus_Application_Protocol_V1_1b3.pdf
 */
typedef enum {
	EXCEPTION_ILLEGAL_FUNCTION  		= 0x01,
	EXCEPTION_ILLEGAL_DATA_ADDRESS		= 0x02,
	EXCEPTION_ILLEGAL_DATA_VALUE		= 0x03,
	EXCEPTION_SERVER_DEVICE_FAILURE		= 0x04,
	EXCEPTION_ACKNOWLEDGE				= 0x05,
	EXCEPTION_SERVER_DEVICE_BUSY		= 0x06,
	EXCEPTION_MEMORY_PARITY_ERROR		= 0x08,
	EXCEPTION_GATEWAY_PATH_UNAVAILABLE	= 0x0A,
	EXCEPTION_GATEWAY_TARGET_DEVICE_FAILED_TO_RESPOND = 0x0B
} Modbus_exception_t;

struct modbus_rx {
	uint8_t data[32];
	uint8_t len;
};



/**
 * @brief Modbus driver
 */
class Modbus
{

public:

    Modbus(PinName TX, PinName RX, PinName dir);

    void baud(int baud);

    /*
     * read or write request
     */
    int tx(uint8_t addr, Modbus_func_t func, void* data, uint8_t len);

    /*
     * response to command
     * @return 0 ok
     * @return <0 error
     * @return >0 modbus exception
     */
    int rx(uint8_t* addr, uint8_t* func, void* data, uint8_t *len, uint32_t timeout = 200);

private:

    uint16_t calc_crc(uint8_t* buf, int len);

    void received_char();

    void timeout_callback();

    Serial		_serial;
    DigitalOut	_dir;

	int cnt = 0;

	int _waiting = 0;

	string _tmp_rx;

	Timeout _timeout;

	Mail<modbus_rx, 8> _mail_box;

};
#endif /* MODBUS_H_ */
