#ifndef PRO380_MOD_H_
#define PRO380_MOD_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"
#include "Modbus.h"
#include "PRO380_Mod_registers.h"

/**
 * @brief Modbus driver
 */
class PRO380_Mod {

public:

    PRO380_Mod(uint8_t addr, PinName TX, PinName RX, PinName dir);

    int get_serial_number(uint32_t *val);

    int get_meter_code(uint16_t *val);

    int get_voltage_L3(float *val);

private:

    int		query(uint16_t* tx_data, uint8_t tx_len, uint8_t* rx_data, uint8_t rx_len);

    void	swap(uint8_t* data, uint8_t len);

    Modbus	_modbus;

    uint8_t	_addr;

};
#endif /* PRO380_MOD_H_ */
