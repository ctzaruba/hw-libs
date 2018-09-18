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

	PRO380_Mod electrometer(PRO380_MOD_ADDRESS, X11, X09, X12);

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

	Thread::wait(1000);

	electrometer.get_meter_code(&tmpu16);
	if(!rc){
		to_computer("meter_code = 0x%04X\n", tmpu16);
	} else {
		to_computer("meter_code error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_modbus_id(&tmp16);
	if(!rc){
		to_computer("modbus_id = 0x%04X\n", tmp16);
	} else {
		to_computer("modbus_id error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_baud_rate(&tmp16);
	if(!rc){
		to_computer("baud_rate = %d\n", tmp16);
	} else {
		to_computer("baud_rate error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_protocol_version(&tmpf);
	if(!rc){
		to_computer("protocol_version = %f\n", tmpf);
	} else {
		to_computer("protocol_version error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_software_version(&tmpf);
	if(!rc){
		to_computer("software_version = %f\n", tmpf);
	} else {
		to_computer("software_version error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_hardware_version(&tmpf);
	if(!rc){
		to_computer("hardware_version = %f\n", tmpf);
	} else {
		to_computer("hardware_version error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_meter_amps(&tmp16);
	if(!rc){
		to_computer("meter_amps = %d\n", tmp16);
	} else {
		to_computer("meter_amps error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_ct_ratio(&tmpu16);
	if(!rc){
		to_computer("ct_ratio = %d\n", tmpu16);
	} else {
		to_computer("ct_ratio error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_s0_output_rate(&tmpf);
	if(!rc){
		to_computer("s0_output_rate = %f\n", tmpf);
	} else {
		to_computer("s0_output_rate error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_combination_code(&tmp16);
	if(!rc){
		to_computer("combination_code = %d\n", tmp16);
	} else {
		to_computer("combination_code error = %d\n", rc);
	}

	Thread::wait(1000);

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

	Thread::wait(1000);

	rc = electrometer.get_current_direction(tmpch);
	if(!rc){
		to_computer("current_direction = %s\n", tmpch);
	} else {
		to_computer("current_direction error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_L2_current_direction(tmpch);
	if(!rc){
		to_computer("L2_current_direction = 0x%04X\n", tmpch);
	} else {
		to_computer("L2_current_direction error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_L3_current_direction(tmpch);
	if(!rc){
		to_computer("L3_current_direction = 0x%04X\n", tmpch);
	} else {
		to_computer("L3_current_direction error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_error_code(&tmp16);
	if(!rc){
		to_computer("error_code = %d\n", tmp16);
	} else {
		to_computer("error_code error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_power_down_counter(&tmp16);
	if(!rc){
		to_computer("power_down_counter = %d\n", tmp16);
	} else {
		to_computer("power_down_counter error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_present_quadrant(&tmp16);
	if(!rc){
		to_computer("present_quadrant = %d\n", tmp16);
	} else {
		to_computer("present_quadrant error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_l1_quadrant(&tmp16);
	if(!rc){
		to_computer("l1_quadrant = %d\n", tmp16);
	} else {
		to_computer("l1_quadrant error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_l2_quadrant(&tmp16);
	if(!rc){
		to_computer("l2_quadrant = %d\n", tmp16);
	} else {
		to_computer("l2_quadrant error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_l3_quadrant(&tmp16);
	if(!rc){
		to_computer("l3_quadrant = %d\n", tmp16);
	} else {
		to_computer("l3_quadrant error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_checksum(&tmp32);
	if(!rc){
		to_computer("checksum = 0x%08X\n", tmp32);
	} else {
		to_computer("checksum error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_active_status_word(&tmp32);
	if(!rc){
		to_computer("active_status_word = 0x%08X\n", tmp32);
	} else {
		to_computer("active_status_word error = %d\n", rc);
	}

	Thread::wait(1000);

	rc = electrometer.get_ct_mode(&tmp16);
	if(!rc){
		to_computer("ct_mode = %d\n", tmp16);
	} else {
		to_computer("ct_mode error = %d\n", rc);
	}

	Thread::wait(1000);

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

