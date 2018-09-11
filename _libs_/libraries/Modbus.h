#ifndef MODBUS_H_
#define MODBUS_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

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

/**
 * @brief Modbus driver
 */
class   Modbus
{

public:

    Modbus(PinName TX, PinName RX, PinName dir);

private:

    Serial		_serial;
    DigitalOut	_dir;

};
#endif /* MODBUS_H_ */
