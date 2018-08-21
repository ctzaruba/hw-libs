#include "byzance.h"
#include "atsense.h"

#define BYZANCE_OVER_USB 1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t		 tmp32 = 0;

Atsense 		* sens;
uint32_t		pom = 0;
osThreadId 		mainThreadID;
DigitalOut		relay_1(Y03), relay_2(Y04), relay_3(Y05);

float integrated_values[3];

void save_data();

// Prototyp, který bude vybírat, kam se konzole vypisuje
void to_computer(const char* format, ...);

// Blocko inputs (HW output)
ANALOG_OUTPUT(blocko_phase_1);		// Actual power on phase 1 [W] (accumulated in 1 second)
ANALOG_OUTPUT(blocko_phase_2);		// Actual power on phase 2 [W] (accumulated in 1 second)
ANALOG_OUTPUT(blocko_phase_3);		// Actual power on phase 3 [W] (accumulated in 1 second)

/**
 * Switch 230VAC rele On/OFF.
 * Input value from blocko to hardware.
 * Input values are 0 or 1.
 */
DIGITAL_INPUT(blocko_relay_1, {
	if(value == 0){
		to_computer("Relay 1 = %d\n", (int) 0);
		relay_1.write(0);
	} else {
		to_computer("Relay 1 = %d\n", (int) 1);
		relay_1.write(1);
	}
});
DIGITAL_INPUT(blocko_relay_2, {
	if(value == 0){
		to_computer("Relay 2 = %d\n", (int) 0);
		relay_2.write(0);
	} else {
		to_computer("Relay 2 = %d\n", (int) 1);
		relay_2.write(1);
	}
});

DIGITAL_INPUT(blocko_relay_3, {
	if(value == 0){
		to_computer("Relay 3 = %d\n", (int) 0);
		relay_3.write(0);
	} else {
		to_computer("Relay 3 = %d\n", (int) 1);
		relay_3.write(1);
	}
});


// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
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

Timer t;

//EventQueue _queue;

/**
 * Pick up result from electricity meter class.
 */
void get_results(float * power, uint8_t len){

	/*
	switch (len){
		case 1:
			blocko_phase_1(power[0]);
			to_computer("Power: %4.1f\n", power[0]);
			break;
		case 2:
			blocko_phase_1(power[0]);
			blocko_phase_2(power[1]);
			to_computer("Power: %4.1f, %4.1f\n", power[0], power[1]);
			break;
		case 3:
			blocko_phase_1(power[0]);
			blocko_phase_2(power[1]);
			blocko_phase_3(power[2]);
			to_computer("Power: %4.1f, %4.1f, %4.1f\n", power[0], power[1], power[2]);
			break;
		default:
			to_computer("Invalid phases count.\n");
	}
	*/
}

void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	mainThreadID = osThreadGetId();

	/*
	 * Load initial values from the previous run
	 */

	to_computer("sizeof = %d\n", 3*sizeof(float));

	Flash::read(0, integrated_values, 3*sizeof(float));

	// for the first time, the whole flash is set to 0xFF
	// we need to chane it to 0x00
	bool changed = false;
	for(uint8_t i = 0; i<3; i++){
		// https://stackoverflow.com/questions/570669/checking-if-a-double-or-float-is-nan-in-c
		// check if float is NaN (0xFFFFFFFF)
		if(integrated_values[i] != integrated_values[i]){
			integrated_values[i] = 0.0;
			changed = true;
		}
	}

	if(changed){
		Flash::write(0, integrated_values, 3*sizeof(float));
	}

	sens = new Atsense();
	sens->init(integrated_values, 3);
	sens->attach_results(&get_results);

	// save data every minute
	//_queue.call_every(10000, save_data);

	t.start();

}

void loop(){

	//_queue.dispatch();
	/*
	if(t.read_ms()>10000){
		t.reset();
		save_data();
	}
	*/

	to_computer("ip=%s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);

	/*if(relay_1.read() == 0){
		relay_1.write(1); relay_2.write(1); relay_3.write(1);
	} else {
		relay_1.write(0); relay_2.write(0); relay_3.write(0);
	}*/
	Thread::wait(1000);
}

void save_data(){
	to_computer("Saving data...\n");

	float fake[3];

	Flash::write(0, fake, 3*sizeof(float));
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



