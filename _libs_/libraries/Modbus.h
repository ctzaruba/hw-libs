#ifndef MODBUS_H_
#define MODBUS_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#define MODBUS_DATA_SIZE	32

typedef enum
{
  READ_COILS 				= 01,
  READ_DISCRETE_INPUTS		= 02,
  READ_HOLDING_REGISTERS	= 03,
  READ_INPUT_REGISTERS		= 04,
  WRITE_SINGLE_COIL			= 05,
  WRITE_SINGLE_REGISTER		= 06,
  WRITE_MULTIPLE_COILS		= 15,
  WRITE_MULTIPLE_REGISTERS	= 16
} Modbus_Func_t;  

struct modbus_rx{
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
    int tx(uint8_t addr, Modbus_Func_t func, void* data, uint8_t len);

    /*
     * response to command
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
