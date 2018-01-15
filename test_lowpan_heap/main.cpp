#include "byzance.h"
#include "nsdynmemLIB.h"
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
	//Console::enable(true);
}

void loop(){


	Byzance::get_uptime(&tmp32);
	const mem_stat_t *heap_info = ns_dyn_mem_get_mem_stat();
	if (heap_info) {
		to_computer("heap size: %d reserved: %d reserved max: %d alloc fail: %d\n",heap_info->heap_sector_size,heap_info->heap_sector_allocated_bytes,heap_info->heap_sector_allocated_bytes_max,heap_info->heap_alloc_fail_cnt);
	}else{
		to_computer("no heap info\n");
	}

	Thread::wait(1000);
}

void to_computer(const char* format, ...){


	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);
	Console::log(buffer);
	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}



