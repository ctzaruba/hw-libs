#include "byzance.h"
#include "atsense.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;

Atsense 		* sens;
//InterruptIn  	irq(Y18);
uint32_t		pom = 0;
osThreadId 		mainThreadID;
DigitalOut		relay_1(Y03), relay_2(Y04), relay_3(Y05);


void pokus(void){
	pom = 1856;
	//sens->status();
	osSignalSet(mainThreadID, 0x1);
}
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

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){
	mainThreadID = osThreadGetId();

	//irq.fall(&pokus);

	sens = new Atsense();
	sens->init();

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

}

void loop(){
	to_computer("ip=%s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
	to_computer("uptime=%d\n", tmp32);

	uint32_t current[3], voltage[3];
	float current_f[3], voltage_f[3];

	//sens->read_chip(current, voltage);

	//sens->recalc(current, voltage, current_f, voltage_f);
	//sens->status();

	if(relay_1.read() == 0){
		relay_1.write(1); relay_2.write(1); relay_3.write(1);
	} else {
		relay_1.write(0); relay_2.write(0); relay_3.write(0);
	}
	Thread::wait(10000);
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



