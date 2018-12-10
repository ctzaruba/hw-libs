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

void save_data(void* data, uint32_t size);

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

bool new_data = 0;

results_t results;

/**
 * Pick up result from electricity meter class.
 */
void new_results(){

	new_data = 1;

}

void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	mainThreadID = osThreadGetId();

	/*
	 * Load initial values from the previous run
	 */
	float integrated_values[3];
	Flash::read(0, integrated_values, sizeof(integrated_values));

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
		Flash::write(0, integrated_values, sizeof(integrated_values));
	}

	sens = new Atsense();
	sens->init(integrated_values, 3);
	sens->results_measured(&new_results);

	t.start();

}

void loop(){

	if(new_data){
		sens->get_results(&results);

		for(uint8_t i = 0; i<3; i++){
			to_computer("main: phase = %d\n", i);
			to_computer("main: - actual pwr: %.7f (W)\n", results.current_power[i]);
			to_computer("main: - total integrated pwr: %.7f (Wh)\n", results.total_power[i]);
			to_computer("main: - rms current = %f (A), voltage = %f (V)\n", results.rms[i].current, results.rms[i].voltage);
			to_computer("main: - frequency = %f Hz\n", results.frequency[i]);
			to_computer("main: - phase shift deg = %.1f, rad = %.3f, cosphi = %.3f\n", results.shift[i].deg, results.shift[i].rad, results.shift[i].cosphi);
			to_computer("main: - signal type = %d\n", results.type[i]);

		}

		to_computer("**************************\n");

		if(t.read_ms()>10000){
			t.reset();
			save_data(results.total_power, sizeof(results.total_power));
		}

		new_data = 0;
	}

	to_computer("ip=%s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);

	ThisThread::sleep_for(1000);
}

void save_data(void* data, uint32_t size){
	to_computer("*********** Saving data...\n");

	Flash::write(0, data, size);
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



