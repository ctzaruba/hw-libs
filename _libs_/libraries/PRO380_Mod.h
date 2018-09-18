#ifndef PRO380_MOD_H_
#define PRO380_MOD_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"
#include "Modbus.h"
#include "PRO380_Mod_registers.h"

typedef enum {
	PRO380_PHASE_1  	= 0x01,
	PRO380_PHASE_2		= 0x02,
	PRO380_PHASE_3		= 0x03
} PRO380_phase_t;

typedef enum {
	PRO380_TARIFF_T1  	= 0x01,
	PRO380_TARIFF_T2	= 0x02
} PRO380_tariff_t;

/**
 * @brief Modbus driver
 */
class PRO380_Mod {

public:

    PRO380_Mod(uint8_t addr, PinName TX, PinName RX, PinName dir);

    /*
     * 0x4000
     */

    int get_serial_number(uint32_t *val);

    int get_meter_code(uint16_t *val);

    int get_modbus_id(int16_t *val);

    int get_baud_rate(int16_t *val);

    int get_protocol_version(float *val);

    int get_software_version(float *val);

    int get_hardware_version(float *val);

    int get_meter_amps(int16_t *val);

    // PRO380CT only
    int get_ct_ratio(uint16_t *val);

    int get_s0_output_rate(float *val);

    int get_combination_code(int16_t *val);

    int get_lcd_cycle_time(int16_t *val);

    int get_parity_setting(int16_t *val);

    int get_current_direction(char *val);

    int get_L2_current_direction(char *val);

    int get_L3_current_direction(char *val);

    int get_error_code(int16_t *val);

    int get_power_down_counter(int16_t *val);

    int get_present_quadrant(int16_t *val);

    int get_l1_quadrant(int16_t *val);

    int get_l2_quadrant(int16_t *val);

    int get_l3_quadrant(int16_t *val);

    int get_checksum(uint32_t *val);

    int get_active_status_word(uint32_t *val);

    int get_ct_mode(int16_t *val);

    /*
     * 0x5000
     */

    int get_voltage(float *val);

    int get_voltage(PRO380_phase_t pha, float *val);

    int get_grid_frequency(float *val);

    int get_current(float *val);

    int get_current(PRO380_phase_t pha, float *val);

    int get_total_active_power(float *val);

    int get_active_power(PRO380_phase_t pha, float *val);

    int get_total_reactive_power(float *val);

    int get_reactive_power(PRO380_phase_t pha, float *val);

    int get_total_apparent_power(float *val);

    int get_aparent_power(PRO380_phase_t pha, float *val);

    int get_power_factor(float *val);

    int get_power_factor(PRO380_phase_t pha, float *val);

    /*
     * 0x6000
     */
    int get_total_active_energy(float *val);

    int get_total_active_energy(PRO380_tariff_t t, float *val);

    int get_total_active_energy(PRO380_phase_t pha, float *val);

    int get_forward_active_energy(float *val);

    int get_forward_active_energy(PRO380_tariff_t t, float *val);

    int get_forward_active_energy(PRO380_phase_t pha, float *val);

    int get_reverse_active_energy(float *val);

    int get_reverse_active_energy(PRO380_tariff_t t, float *val);

    int get_reverse_active_energy(PRO380_phase_t pha, float *val);

    int get_total_reactive_energy(float *val);

    int get_total_reactive_energy(PRO380_tariff_t t, float *val);

    int get_total_reactive_energy(PRO380_phase_t pha, float *val);

    int get_forward_reactive_energy(float *val);

    int get_forward_reactive_energy(PRO380_tariff_t t, float *val);

    int get_forward_reactive_energy(PRO380_phase_t pha, float *val);

    int get_reverse_reactive_energy(float *val);

    int get_reverse_reactive_energy(PRO380_tariff_t t, float *val);

    int get_reverse_reactive_energy(PRO380_phase_t pha, float *val);

    int get_tariff(int16_t *val);

    int get_resettable_day_counter(float *val);

private:

    int		query(uint16_t* tx_data, uint8_t tx_len, uint8_t* rx_data, uint8_t rx_len);

    void	swap(uint8_t* data, uint8_t len);

    Modbus	_modbus;

    uint8_t	_addr;

};
#endif /* PRO380_MOD_H_ */
