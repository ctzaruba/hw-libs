#include "byzance.h"
#include "iButton.h"
//Code created by Andres Sosa
//iButton reader cables: white-> Plate  gray-> ground  yellow->Common Cathode  green-> Green LED anode  brown-> Red LED Anode
//connect Plate directly to the digital pin and to 3v3 trough a pull up resistor 2.2k.


#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

iButton *readeropto;
iButton *readernormal;
void to_computer(const char* format, ...);
void show_code_opto(char* code);
void show_code_normal(char* code);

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

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	// Create object of optocoupled iButton reader -> IN | OUT | GREEN_LED (Not connected) | RED_LED (Not connected)
	readeropto = new iButton(X13, X14, NC, NC);

	// Create object of normally connected iButton reader -> ONEWIRE_PIN | GREEN_LED (Not connected) | RED_LED (Not connected)
	readernormal = new iButton(X01, NC, NC);

	if(readeropto->check_reader()){
		to_computer("readeropto not found\n");
	}

	if(readernormal->check_reader()){
		to_computer("readernormal not found\n");
	}

	// Attach function "show_code_opto" to button found callback
	readeropto->attach_button_found(&show_code_opto);

	readernormal->attach_button_found(&show_code_normal);

}

void loop(){

	// Nothing in loop needed, checking if there is a button in reader does ticker in iButton class in background.
	ThisThread::sleep_for(1000);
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

void show_code_opto(char* code){
	to_computer("Opto iButton code is = %s\n", code);

}

void show_code_normal(char* code){
	to_computer("Normal Ibutton code is = %s\n", code);
}
