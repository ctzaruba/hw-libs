#include "byzance.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void to_computer(const char* format, ...);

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

	to_computer("******************************\n");
	to_computer("***  LIST OF %d VECTORS in RAM from 0x%08X\n", NVIC_NUM_VECTORS, 0x20000000);
	for(uint32_t i=0; i<NVIC_NUM_VECTORS; i++){
		uint32_t value = *(uint32_t *)(0x20000000 + 4*i);
		to_computer("%3i = 0x%08X\n", i, value);
	}
	to_computer("******************************\n");
	to_computer("***  LIST OF %d VECTORS in FLASH from 0x%08X\n", NVIC_NUM_VECTORS, 0x08010000);
	for(uint32_t i=0; i<NVIC_NUM_VECTORS; i++){
		uint32_t value = *(uint32_t *)(0x08010000 + 4*i);
		to_computer("%3i = 0x%08X\n", i, value);
	}
	to_computer("******************************\n");

}


void loop(){

	to_computer("end of program\n");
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

