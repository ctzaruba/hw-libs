#include "byzance.h"
#include "EM1300.h"
#include "EC310.h"
//EM1300 br(X11,X09,115200);

#define MCU_M_PWM_1 Y06
#define MCU_M_DIR_1 Y03
#define MCU_M_PWR_1 Y04
#define MCU_M_ERR_1 Y05

#define MCU_M_PWM_2 Y08
#define MCU_M_DIR_2 Y12
#define MCU_M_PWR_2 Y13
#define MCU_M_ERR_2 Y14

EC310 motor_top(MCU_M_PWM_1, MCU_M_DIR_1, MCU_M_PWR_1, MCU_M_ERR_1);
EC310 motor_bot(MCU_M_PWM_2, MCU_M_DIR_2, MCU_M_PWR_2, MCU_M_ERR_2);

DigitalOut relay(X01);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t tmp32 = 0;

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
	relay = 0;
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
	motor_bot.run_clockwise(20.0);
	motor_bot.run_anticlockwise(20.0);
}

void loop(){
	Thread::wait(5000);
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



