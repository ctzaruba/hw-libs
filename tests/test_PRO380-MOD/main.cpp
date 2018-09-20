#include "byzance.h"
#include "PRO380_Mod.h"

void to_computer(const char* format, ...);

#define PRO380_MOD_ADDRESS	0x01

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

PRO380_Mod electrometer(PRO380_MOD_ADDRESS, X11, X09, X12);

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

void init(){

}

void loop() {

	int16_t		tmp16;
	uint16_t	tmpu16;
	uint32_t	tmp32;
	float		tmpf;
	char		tmpch[32];

	int			rc = 0;

	rc = electrometer.get_serial_number(&tmp32);
	if(!rc){
		to_computer("serial_number = 0x%08X\n", tmp32);
	} else {
		to_computer("serial_number error = %d\n", rc);
	}

	electrometer.get_meter_code(&tmpu16);
	if(!rc){
		to_computer("meter_code = 0x%04X\n", tmpu16);
	} else {
		to_computer("meter_code error = %d\n", rc);
	}

	rc = electrometer.get_modbus_id(&tmp16);
	if(!rc){
		to_computer("modbus_id = 0x%04X\n", tmp16);
	} else {
		to_computer("modbus_id error = %d\n", rc);
	}

	rc = electrometer.get_baud_rate(&tmp16);
	if(!rc){
		to_computer("baud_rate = %d\n", tmp16);
	} else {
		to_computer("baud_rate error = %d\n", rc);
	}

	rc = electrometer.get_protocol_version(&tmpf);
	if(!rc){
		to_computer("protocol_version = %f\n", tmpf);
	} else {
		to_computer("protocol_version error = %d\n", rc);
	}

	rc = electrometer.get_software_version(&tmpf);
	if(!rc){
		to_computer("software_version = %f\n", tmpf);
	} else {
		to_computer("software_version error = %d\n", rc);
	}

	rc = electrometer.get_hardware_version(&tmpf);
	if(!rc){
		to_computer("hardware_version = %f\n", tmpf);
	} else {
		to_computer("hardware_version error = %d\n", rc);
	}

	rc = electrometer.get_meter_amps(&tmp16);
	if(!rc){
		to_computer("meter_amps = %d\n", tmp16);
	} else {
		to_computer("meter_amps error = %d\n", rc);
	}

	rc = electrometer.get_ct_ratio(&tmpu16);
	if(!rc){
		to_computer("ct_ratio = %d\n", tmpu16);
	} else {
		to_computer("ct_ratio error = %d\n", rc);
	}

	rc = electrometer.get_s0_output_rate(&tmpf);
	if(!rc){
		to_computer("s0_output_rate = %f\n", tmpf);
	} else {
		to_computer("s0_output_rate error = %d\n", rc);
	}

	rc = electrometer.get_combination_code(&tmp16);
	if(!rc){
		to_computer("combination_code = %d\n", tmp16);
	} else {
		to_computer("combination_code error = %d\n", rc);
	}

	rc = electrometer.get_lcd_cycle_time(&tmp16);
	if(!rc){
		to_computer("lcd_cycle_time = %d\n", tmp16);
	} else {
		to_computer("lcd_cycle_time error = %d\n", rc);
	}

	rc = electrometer.get_parity_setting(&tmp16);
	if(!rc){
		to_computer("parity_setting = %d\n", tmp16);
	} else {
		to_computer("parity_setting error = %d\n", rc);
	}

	rc = electrometer.get_current_direction(tmpch);
	if(!rc){
		to_computer("current_direction = %s\n", tmpch);
	} else {
		to_computer("current_direction error = %d\n", rc);
	}

	rc = electrometer.get_L2_current_direction(tmpch);
	if(!rc){
		to_computer("L2_current_direction = 0x%04X\n", tmpch);
	} else {
		to_computer("L2_current_direction error = %d\n", rc);
	}

	rc = electrometer.get_L3_current_direction(tmpch);
	if(!rc){
		to_computer("L3_current_direction = 0x%04X\n", tmpch);
	} else {
		to_computer("L3_current_direction error = %d\n", rc);
	}

	rc = electrometer.get_error_code(&tmp16);
	if(!rc){
		to_computer("error_code = %d\n", tmp16);
	} else {
		to_computer("error_code error = %d\n", rc);
	}

	rc = electrometer.get_power_down_counter(&tmp16);
	if(!rc){
		to_computer("power_down_counter = %d\n", tmp16);
	} else {
		to_computer("power_down_counter error = %d\n", rc);
	}

	rc = electrometer.get_present_quadrant(&tmp16);
	if(!rc){
		to_computer("present_quadrant = %d\n", tmp16);
	} else {
		to_computer("present_quadrant error = %d\n", rc);
	}

	rc = electrometer.get_l1_quadrant(&tmp16);
	if(!rc){
		to_computer("l1_quadrant = %d\n", tmp16);
	} else {
		to_computer("l1_quadrant error = %d\n", rc);
	}

	rc = electrometer.get_l2_quadrant(&tmp16);
	if(!rc){
		to_computer("l2_quadrant = %d\n", tmp16);
	} else {
		to_computer("l2_quadrant error = %d\n", rc);
	}

	rc = electrometer.get_l3_quadrant(&tmp16);
	if(!rc){
		to_computer("l3_quadrant = %d\n", tmp16);
	} else {
		to_computer("l3_quadrant error = %d\n", rc);
	}

	rc = electrometer.get_checksum(&tmp32);
	if(!rc){
		to_computer("checksum = 0x%08X\n", tmp32);
	} else {
		to_computer("checksum error = %d\n", rc);
	}

	rc = electrometer.get_active_status_word(&tmp32);
	if(!rc){
		to_computer("active_status_word = 0x%08X\n", tmp32);
	} else {
		to_computer("active_status_word error = %d\n", rc);
	}

	rc = electrometer.get_ct_mode(&tmp16);
	if(!rc){
		to_computer("ct_mode = %d\n", tmp16);
	} else {
		to_computer("ct_mode error = %d\n", rc);
	}

	/*
	 * 0x5000
	 */

	rc = electrometer.get_voltage(&tmpf);
	if(!rc){
		to_computer("voltage = %f\n", tmpf);
	} else {
		to_computer("voltage error = %d\n", rc);
	}

	rc = electrometer.get_voltage(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("voltage_L1 = %f\n", tmpf);
	} else {
		to_computer("voltage_L1 error = %d\n", rc);
	}

	rc = electrometer.get_voltage(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("voltage_L2 = %f\n", tmpf);
	} else {
		to_computer("voltage_L2 error = %d\n", rc);
	}

	rc = electrometer.get_voltage(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("voltage_L3 = %f\n", tmpf);
	} else {
		to_computer("voltage_L3 error = %d\n", rc);
	}

	rc = electrometer.get_grid_frequency(&tmpf);

	if(!rc){
		to_computer("grid_frequency = %f\n", tmpf);
	} else {
		to_computer("grid_frequency error = %d\n", rc);
	}

	rc = electrometer.get_current(&tmpf);
	if(!rc){
		to_computer("current = %f\n", tmpf);
	} else {
		to_computer("current error = %d\n", rc);
	}

	rc = electrometer.get_current(PRO380_PHASE_1, &tmpf);

	if(!rc){
		to_computer("current_L1 = %f\n", tmpf);
	} else {
		to_computer("current_L1 error = %d\n", rc);
	}

	rc = electrometer.get_current(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("current_L2 = %f\n", tmpf);
	} else {
		to_computer("current_L2 error = %d\n", rc);
	}

	rc = electrometer.get_current(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("current_L3 = %f\n", tmpf);
	} else {
		to_computer("current_L3 error = %d\n", rc);
	}

	rc = electrometer.get_total_active_power(&tmpf);
	if(!rc){
		to_computer("total_active_power = %f\n", tmpf);
	} else {
		to_computer("total_active_power error = %d\n", rc);
	}

	rc = electrometer.get_active_power(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("active_power_L1 = %f\n", tmpf);
	} else {
		to_computer("active_power_L1 error = %d\n", rc);
	}

	rc = electrometer.get_active_power(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("active_power_L2 = %f\n", tmpf);
	} else {
		to_computer("active_power_L2 error = %d\n", rc);
	}

	rc = electrometer.get_active_power(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("active_power_L3 = %f\n", tmpf);
	} else {
		to_computer("active_power_L3 error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_power(&tmpf);
	if(!rc){
		to_computer("total_reactive_power = %f\n", tmpf);
	} else {
		to_computer("total_reactive_power error = %d\n", rc);
	}

	rc = electrometer.get_reactive_power(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("reactive_power_L1 = %f\n", tmpf);
	} else {
		to_computer("reactive_power_L1 error = %d\n", rc);
	}

	rc = electrometer.get_reactive_power(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("reactive_power_L2 = %f\n", tmpf);
	} else {
		to_computer("reactive_power_L2 error = %d\n", rc);
	}

	rc = electrometer.get_reactive_power(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("reactive_power_L3 = %f\n", tmpf);
	} else {
		to_computer("reactive_power_L3 error = %d\n", rc);
	}

	rc = electrometer.get_total_apparent_power(&tmpf);
	if(!rc){
		to_computer("total_apparent_power = %f\n", tmpf);
	} else {
		to_computer("total_apparent_power error = %d\n", rc);
	}

	rc = electrometer.get_aparent_power(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("apparent_power_L1 = %f\n", tmpf);
	} else {
		to_computer("apparent_power_L1 error = %d\n", rc);
	}

	rc = electrometer.get_aparent_power(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("apparent_power_L2 = %f\n", tmpf);
	} else {
		to_computer("apparent_power_L2 error = %d\n", rc);
	}

	rc = electrometer.get_aparent_power(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("apparent_power_L3 = %f\n", tmpf);
	} else {
		to_computer("apparent_power_L3 error = %d\n", rc);
	}

	rc = electrometer.get_power_factor(&tmpf);
	if(!rc){
		to_computer("power_factor = %f\n", tmpf);
	} else {
		to_computer("power_factor error = %d\n", rc);
	}

	rc = electrometer.get_power_factor(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("power_factor_L1 = %f\n", tmpf);
	} else {
		to_computer("power_factor_L1 error = %d\n", rc);
	}

	rc = electrometer.get_power_factor(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("power_factor_L2 = %f\n", tmpf);
	} else {
		to_computer("power_factor_L2 error = %d\n", rc);
	}

	rc = electrometer.get_power_factor(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("power_factor_L3 = %f\n", tmpf);
	} else {
		to_computer("power_factor_L3 error = %d\n", rc);
	}

	/*
	 * 0x6000
	 */
	rc = electrometer.get_total_active_energy(&tmpf);
	if(!rc){
		to_computer("total_active_energy = %f\n", tmpf);
	} else {
		to_computer("total_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_active_energy(PRO380_TARIFF_T1, &tmpf);
	if(!rc){
		to_computer("T1_total_active_energy = %f\n", tmpf);
	} else {
		to_computer("T1_total_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_active_energy(PRO380_TARIFF_T2, &tmpf);
	if(!rc){
		to_computer("T2_total_active_energy = %f\n", tmpf);
	} else {
		to_computer("T2_total_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_active_energy(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("L1_total_active_energy = %f\n", tmpf);
	} else {
		to_computer("L1_total_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_active_energy(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("L2_total_active_energy = %f\n", tmpf);
	} else {
		to_computer("L2_total_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_active_energy(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("L3_total_active_energy = %f\n", tmpf);
	} else {
		to_computer("L3_total_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_active_energy(&tmpf);
	if(!rc){
		to_computer("forward_active_energy = %f\n", tmpf);
	} else {
		to_computer("forward_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_active_energy(PRO380_TARIFF_T1, &tmpf);
	if(!rc){
		to_computer("T1_forward_active_energy = %f\n", tmpf);
	} else {
		to_computer("T1_forward_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_active_energy(PRO380_TARIFF_T2, &tmpf);
	if(!rc){
		to_computer("T2_forward_active_energy = %f\n", tmpf);
	} else {
		to_computer("T2_forward_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_active_energy(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("L1_forward_active_energy = %f\n", tmpf);
	} else {
		to_computer("L1_forward_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_active_energy(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("L2_forward_active_energy = %f\n", tmpf);
	} else {
		to_computer("L2_forward_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_active_energy(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("L3_forward_active_energy = %f\n", tmpf);
	} else {
		to_computer("L3_forward_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_active_energy(&tmpf);
	if(!rc){
		to_computer("reverse_active_energy = %f\n", tmpf);
	} else {
		to_computer("reverse_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_active_energy(PRO380_TARIFF_T1, &tmpf);
	if(!rc){
		to_computer("T1_reverse_active_energy = %f\n", tmpf);
	} else {
		to_computer("T1_reverse_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_active_energy(PRO380_TARIFF_T2, &tmpf);
	if(!rc){
		to_computer("T2_reverse_active_energy = %f\n", tmpf);
	} else {
		to_computer("T2_reverse_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_active_energy(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("L1_reverse_active_energy = %f\n", tmpf);
	} else {
		to_computer("L1_reverse_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_active_energy(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("L2_reverse_active_energy = %f\n", tmpf);
	} else {
		to_computer("L2_reverse_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_active_energy(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("L3_reverse_active_energy = %f\n", tmpf);
	} else {
		to_computer("L3_reverse_active_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_energy(&tmpf);
	if(!rc){
		to_computer("total_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("total_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_energy(PRO380_TARIFF_T1, &tmpf);
	if(!rc){
		to_computer("T1_total_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("T1_total_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_energy(PRO380_TARIFF_T2, &tmpf);
	if(!rc){
		to_computer("T2_total_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("T2_total_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_energy(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("L1_total_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L1_total_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_energy(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("L2_total_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L2_total_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_total_reactive_energy(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("L3_total_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L3_total_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_reactive_energy(&tmpf);
	if(!rc){
		to_computer("forward_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("forward_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_reactive_energy(PRO380_TARIFF_T1, &tmpf);
	if(!rc){
		to_computer("T1_forward_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("T1_forward_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_reactive_energy(PRO380_TARIFF_T2, &tmpf);
	if(!rc){
		to_computer("T2_forward_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("T2_forward_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_reactive_energy(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("L1_forward_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L1_forward_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_reactive_energy(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("L2_forward_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L2_forward_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_forward_reactive_energy(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("L3_forward_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L3_forward_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_reactive_energy(&tmpf);
	if(!rc){
		to_computer("reverse_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("reverse_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_reactive_energy(PRO380_TARIFF_T1, &tmpf);;
	if(!rc){
		to_computer("T1_reverse_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("T1_reverse_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_reactive_energy(PRO380_TARIFF_T2, &tmpf);
	if(!rc){
		to_computer("T2_reverse_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("T2_reverse_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_reactive_energy(PRO380_PHASE_1, &tmpf);
	if(!rc){
		to_computer("L1_reverse_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L1_reverse_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_reactive_energy(PRO380_PHASE_2, &tmpf);
	if(!rc){
		to_computer("L2_reverse_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L2_reverse_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_reverse_reactive_energy(PRO380_PHASE_3, &tmpf);
	if(!rc){
		to_computer("L3_reverse_reactive_energy = %f\n", tmpf);
	} else {
		to_computer("L3_reverse_reactive_energy error = %d\n", rc);
	}

	rc = electrometer.get_tariff(&tmp16);
	if(!rc){
		to_computer("tariff = %d\n", tmp16);
	} else {
		to_computer("tariff error = %d\n", rc);
	}

	rc = electrometer.get_resettable_day_counter(&tmpf);
	if(!rc){
		to_computer("resettable_day_counter = %f\n", tmpf);
	} else {
		to_computer("resettable_day_counter error = %d\n", rc);
	}

	to_computer("*******************************\n");

}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}

