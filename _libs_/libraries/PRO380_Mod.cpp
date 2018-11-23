#include "PRO380_Mod.h"

REGISTER_DEBUG(PRO380_Mod);

PRO380_Mod::PRO380_Mod(uint8_t addr, PinName TX, PinName RX, PinName dir): _modbus(TX, RX, dir){

	_addr = addr;

}

/*
 * 0x4000
 */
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

int PRO380_Mod::get_modbus_id(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_MODBUS_ID_ADDR;
	tx_data[1] = PRO380_MOD_REG_MODBUS_ID_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_baud_rate(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_BAUD_RATE_ADDR;
	tx_data[1] = PRO380_MOD_REG_BAUD_RATE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_protocol_version(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_PROTOCOL_VERSION_ADDR;
	tx_data[1] = PRO380_MOD_REG_PROTOCOL_VERSION_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_software_version(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_SOFTWARE_VERSION_ADDR;
	tx_data[1] = PRO380_MOD_REG_SOFTWARE_VERSION_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_hardware_version(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_HARDWARE_VERSION_ADDR;
	tx_data[1] = PRO380_MOD_REG_HARDWARE_VERSION_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_meter_amps(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_METER_AMPS_ADDR;
	tx_data[1] = PRO380_MOD_REG_METER_AMPS_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

// PRO380CT only
int PRO380_Mod::get_ct_ratio(uint16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_CT_RATIO_ADDR;
	tx_data[1] = PRO380_MOD_REG_CT_RATIO_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_s0_output_rate(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_S0_OUTPUT_RATE_ADDR;
	tx_data[1] = PRO380_MOD_REG_S0_OUTPUT_RATE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_combination_code(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_COMBINATION_CODE_ADDR;
	tx_data[1] = PRO380_MOD_REG_COMBINATION_CODE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_lcd_cycle_time(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_LCD_CYCLE_TIME_ADDR;
	tx_data[1] = PRO380_MOD_REG_LCD_CYCLE_TIME_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_parity_setting(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_PARITY_SETTING_ADDR;
	tx_data[1] = PRO380_MOD_REG_PARITY_SETTING_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_current_direction(char *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_CURRENT_DIRECTION_ADDR;
	tx_data[1] = PRO380_MOD_REG_CURRENT_DIRECTION_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_L2_current_direction(char *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_L2_CURRENT_DIRECTION_ADDR;
	tx_data[1] = PRO380_MOD_REG_L2_CURRENT_DIRECTION_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_L3_current_direction(char *val){
	{

		uint16_t	tx_data[2];
		uint8_t		rx_len = 0;
		int 		rc = 0;

		tx_data[0] = PRO380_MOD_REG_L3_CURRENT_DIRECTION_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_CURRENT_DIRECTION_LEN;

		rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

		return rc;

	}
}

/*
int PRO380_Mod::get_voltage_L3(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_L3_VOLTAGE_ADDR;
	tx_data[1] = PRO380_MOD_REG_L3_VOLTAGE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}
*/

int PRO380_Mod::get_error_code(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_ERROR_CODE_ADDR;
	tx_data[1] = PRO380_MOD_REG_ERROR_CODE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_power_down_counter(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_POWER_DOWN_COUNTER_ADDR;
	tx_data[1] = PRO380_MOD_REG_POWER_DOWN_COUNTER_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_present_quadrant(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_PRESENT_QUADRANT_ADDR;
	tx_data[1] = PRO380_MOD_REG_PRESENT_QUADRANT_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_l1_quadrant(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_L1_QUADRANT_ADDR;
	tx_data[1] = PRO380_MOD_REG_L1_QUADRANT_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_l2_quadrant(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_L2_QUADRANT_ADDR;
	tx_data[1] = PRO380_MOD_REG_L2_QUADRANT_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_l3_quadrant(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_L3_QUADRANT_ADDR;
	tx_data[1] = PRO380_MOD_REG_L3_QUADRANT_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_checksum(uint32_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_CHECKSUM_ADDR;
	tx_data[1] = PRO380_MOD_REG_CHECKSUM_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_active_status_word(uint32_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_ACTIVE_STATUS_WORD_ADDR;
	tx_data[1] = PRO380_MOD_REG_ACTIVE_STATUS_WORD_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_ct_mode(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_CT_MODE_ADDR;
	tx_data[1] = PRO380_MOD_REG_CT_MODE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

/*
 * 0x5000
 */

int PRO380_Mod::get_voltage(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_VOLTAGE_ADDR;
	tx_data[1] = PRO380_MOD_REG_VOLTAGE_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_voltage(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_VOLTAGE_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_VOLTAGE_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_VOLTAGE_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_VOLTAGE_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_VOLTAGE_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_VOLTAGE_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_grid_frequency(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_GRID_FREQUENCY_ADDR;
	tx_data[1] = PRO380_MOD_REG_GRID_FREQUENCY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_current(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_CURRENT_ADDR;
	tx_data[1] = PRO380_MOD_REG_CURRENT_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_current(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_CURRENT_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_CURRENT_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_CURRENT_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_CURRENT_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_CURRENT_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_CURRENT_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_active_power(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_TOTAL_ACTIVE_POWER_ADDR;
	tx_data[1] = PRO380_MOD_REG_TOTAL_ACTIVE_POWER_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_active_power(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_ACTIVE_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_ACTIVE_POWER_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_ACTIVE_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_ACTIVE_POWER_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_ACTIVE_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_ACTIVE_POWER_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_reactive_power(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_TOTAL_REACTIVE_POWER_ADDR;
	tx_data[1] = PRO380_MOD_REG_TOTAL_REACTIVE_POWER_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_reactive_power(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_REACTIVE_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_REACTIVE_POWER_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_REACTIVE_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_REACTIVE_POWER_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_REACTIVE_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_REACTIVE_POWER_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_apparent_power(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_TOTAL_APPARENT_POWER_ADDR;
	tx_data[1] = PRO380_MOD_REG_TOTAL_APPARENT_POWER_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_aparent_power(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_APPARENT_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_APPARENT_POWER_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_APPARENT_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_APPARENT_POWER_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_APPARENT_POWER_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_APPARENT_POWER_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_power_factor(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_POWER_FACTOR_ADDR;
	tx_data[1] = PRO380_MOD_REG_POWER_FACTOR_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_power_factor(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_POWER_FACTOR_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_POWER_FACTOR_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_POWER_FACTOR_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_POWER_FACTOR_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_POWER_FACTOR_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_POWER_FACTOR_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

/*
 * 0x6000
 */
int PRO380_Mod::get_total_active_energy(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_TOTAL_ACTIVE_ENERGY_ADDR;
	tx_data[1] = PRO380_MOD_REG_TOTAL_ACTIVE_ENERGY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_active_energy(PRO380_tariff_t t, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(t){
	case PRO380_TARIFF_T1:
		tx_data[0] = PRO380_MOD_REG_T1_TOTAL_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T1_TOTAL_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_TARIFF_T2:
		tx_data[0] = PRO380_MOD_REG_T2_TOTAL_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T2_TOTAL_ACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_active_energy(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_TOTAL_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_TOTAL_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_TOTAL_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_TOTAL_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_TOTAL_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_TOTAL_ACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_forward_active_energy(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_FORWARD_ACTIVE_ENERGY_ADDR;
	tx_data[1] = PRO380_MOD_REG_FORWARD_ACTIVE_ENERGY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_forward_active_energy(PRO380_tariff_t t, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(t){
	case PRO380_TARIFF_T1:
		tx_data[0] = PRO380_MOD_REG_T1_FORWARD_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T1_FORWARD_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_TARIFF_T2:
		tx_data[0] = PRO380_MOD_REG_T2_FORWARD_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T2_FORWARD_ACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_forward_active_energy(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_FORWARD_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_FORWARD_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_FORWARD_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_FORWARD_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_FORWARD_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_FORWARD_ACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_reverse_active_energy(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_REVERSE_ACTIVE_ENERGY_ADDR;
	tx_data[1] = PRO380_MOD_REG_REVERSE_ACTIVE_ENERGY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_reverse_active_energy(PRO380_tariff_t t, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(t){
	case PRO380_TARIFF_T1:
		tx_data[0] = PRO380_MOD_REG_T1_REVERSE_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T1_REVERSE_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_TARIFF_T2:
		tx_data[0] = PRO380_MOD_REG_T2_REVERSE_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T2_REVERSE_ACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;
}

int PRO380_Mod::get_reverse_active_energy(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_REVERSE_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_REVERSE_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_REVERSE_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_REVERSE_ACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_REVERSE_ACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_REVERSE_ACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_reactive_energy(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_TOTAL_REACTIVE_ENERGY_ADDR;
	tx_data[1] = PRO380_MOD_REG_TOTAL_REACTIVE_ENERGY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_reactive_energy(PRO380_tariff_t t, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(t){
	case PRO380_TARIFF_T1:
		tx_data[0] = PRO380_MOD_REG_T1_TOTAL_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T1_TOTAL_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_TARIFF_T2:
		tx_data[0] = PRO380_MOD_REG_T2_TOTAL_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T2_TOTAL_REACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_total_reactive_energy(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_TOTAL_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_TOTAL_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_TOTAL_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_TOTAL_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_TOTAL_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_TOTAL_REACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_forward_reactive_energy(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_FORWARD_REACTIVE_ENERGY_ADDR;
	tx_data[1] = PRO380_MOD_REG_FORWARD_REACTIVE_ENERGY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_forward_reactive_energy(PRO380_tariff_t t, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(t){
	case PRO380_TARIFF_T1:
		tx_data[0] = PRO380_MOD_REG_T1_FORWARD_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T1_FORWARD_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_TARIFF_T2:
		tx_data[0] = PRO380_MOD_REG_T2_FORWARD_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T2_FORWARD_REACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;
}

int PRO380_Mod::get_forward_reactive_energy(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_FORWARD_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_FORWARD_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_FORWARD_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_FORWARD_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_FORWARD_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_FORWARD_REACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_reverse_reactive_energy(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_REVERSE_REACTIVE_ENERGY_ADDR;
	tx_data[1] = PRO380_MOD_REG_REVERSE_REACTIVE_ENERGY_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_reverse_reactive_energy(PRO380_tariff_t t, float *val){
	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(t){
	case PRO380_TARIFF_T1:
		tx_data[0] = PRO380_MOD_REG_T1_REVERSE_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T1_REVERSE_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_TARIFF_T2:
		tx_data[0] = PRO380_MOD_REG_T2_REVERSE_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_T2_REVERSE_REACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;
}

int PRO380_Mod::get_reverse_reactive_energy(PRO380_phase_t pha, float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	switch(pha){
	case PRO380_PHASE_1:
		tx_data[0] = PRO380_MOD_REG_L1_REVERSE_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L1_REVERSE_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_2:
		tx_data[0] = PRO380_MOD_REG_L2_REVERSE_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L2_REVERSE_REACTIVE_ENERGY_LEN;
		break;
	case PRO380_PHASE_3:
		tx_data[0] = PRO380_MOD_REG_L3_REVERSE_REACTIVE_ENERGY_ADDR;
		tx_data[1] = PRO380_MOD_REG_L3_REVERSE_REACTIVE_ENERGY_LEN;
		break;
	default:
		return -10;
	}

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_tariff(int16_t *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_TARIFF_ADDR;
	tx_data[1] = PRO380_MOD_REG_TARIFF_LEN;

	rc = query(tx_data, sizeof(tx_data), (uint8_t*)val, rx_len);

	return rc;

}

int PRO380_Mod::get_resettable_day_counter(float *val){

	uint16_t	tx_data[2];
	uint8_t		rx_len = 0;
	int 		rc = 0;

	tx_data[0] = PRO380_MOD_REG_RESETTABLE_DAY_COUNTER_ADDR;
	tx_data[1] = PRO380_MOD_REG_RESETTABLE_DAY_COUNTER_LEN;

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
	_modbus.tx(_addr, FUNCTION_READ_HOLDING_REGISTERS, tx_data, tx_len);


	/*
	 * get response
	 */
	rc = _modbus.rx(&addr, &func, tmp_rx, &rx_len);
	if(rc){

		// error or exception while receiving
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
