#include "byzance.h"
#include "TripleSevenSeg.h"
#include "TLC59116.h"


#define BYZANCE_OVER_USB 1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

// Common variables
uint32_t tmp32 = 0;
InterruptIn btnUsr(USER_BUTTON);
volatile bool button_usr_clicked= 0;
uint32_t i = 0;

// Object for LED segment display and LED bargraph
TripleSevenSeg * seven_segment;
TLC59116 * pwm_driver;



/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);


// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}


void button_usr_fall_callback(){
	button_usr_clicked = 1;
}

void init(){
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));


	// Attach callback for user button
	btnUsr.fall(&button_usr_fall_callback);


    // sSven_segment
	seven_segment = new TripleSevenSeg();
	seven_segment->is_initialized();
	Thread::wait(100);

	// PWM driver init
	pwm_driver = new TLC59116();
	pwm_driver->initialize(X07, X06); 	// I2C SDA, I2C SCL
}

void loop(){
	/*#if BYZANCE_OVER_USB
		to_computer("running over USB\n");
	#else
		to_computer("running over SERIAL\n");
	#endif

	to_computer("ip=%s\n", Byzance::get_ip_address());

	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);*/


	// Change global PWM dimming
	if(button_usr_clicked){
		button_usr_clicked=0;
		to_computer("Button pressed.\n");
		pwm_driver->set_global_pwm(((i % 2) == 0) ? 2 : 0xFF);	// Choose 2 or 255 global PWM value.

	}

	// Display generated numbers from negativ to positive values with maximally two decimal digits.
	seven_segment->display_number(-120 + ((float)i++)/1 + 0.12, 2);


	// PWM dimming of the LED bargraph
	uint8_t pole[16];
	for (uint8_t j = 0; j < 16; j++) {
		pole[j] = i*5;
	}
	pwm_driver->set_all_channels(pole);


	// Wait some time
	Thread::wait(50);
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



