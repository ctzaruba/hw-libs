#include "PRO380_Mod.h"

REGISTER_DEBUG(PRO380_Mod);

PRO380_Mod::PRO380_Mod(uint8_t addr, PinName TX, PinName RX, PinName dir): _modbus(TX, RX, dir){

	_addr = addr;

}

int PRO380_Mod::get_serial_number(uint32_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_SERIAL_NUMBER_ADDR;
	tx_data[1] = PRO380_MOD_REG_SERIAL_NUMBER_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_meter_code(uint16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_METER_CODE_ADDR;
	tx_data[1] = PRO380_MOD_REG_METER_CODE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;


}

int PRO380_Mod::get_voltage_L3(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_L3_VOLTAGE_ADDR;
	tx_data[1] = PRO380_MOD_REG_L3_VOLTAGE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::query(uint16_t* tx_data, uint8_t tx_len, uint8_t* rx_data, uint8_t rx_len) {

	uint8_t tmp_rx[32];
	int rc = 0;
	uint8_t addr = 0;
	uint8_t func = 0;

	// modbus is big endian; MCU is little endian
	// need to swap bytes before send
	for(int i = 0; i<tx_len/2; i++){
		swap((uint8_t*)&tx_data[i], 2);
	}

	/*
	 * send request
	 */
	_modbus.tx(_addr, READ_HOLDING_REGISTERS, tx_data, tx_len);


	/*
	 * get response
	 */
	rc = _modbus.rx(&addr, &func, tmp_rx, &rx_len);
	if(rc){

		// error while receiving
		return rc;

	}

	// modbus is big endian; MCU is little endian
	// need to swap bytes after receive
	swap(tmp_rx, rx_len);
	memcpy(rx_data, tmp_rx, rx_len);

	// okay
	return 0;

}

void PRO380_Mod::swap(uint8_t* data, uint8_t len) {

	char tmp[len];

	/*
	 * TODO: make it in while cycle
	 */
	if(len==4){

		tmp[3] = data[0];
		tmp[2] = data[1];
		tmp[1] = data[2];
		tmp[0] = data[3];

	} else if (len == 2){

		tmp[1] = data[0];
		tmp[0] = data[1];

	} else {

		__ERROR("invalid length = %d\n", len);

		return;
	}

	memcpy(data, tmp, len);
}
