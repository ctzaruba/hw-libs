#include "mbed.h"
#include "byzance.h"
#include "IntMem.h"
#include "intmem_config.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

uint32_t i 			= 0;
uint32_t j 			= 0;
uint32_t size		= 0;
uint32_t bytes_ok	= 0;
uint32_t bytes_err	= 0;

// handle with care the data offset
// you can damage main program in MCU
#define DATA_SIZE		2048
#define DATA_ITERATION	20
#define DATA_OFFSET		1024*1024
#define DATA_AUTOERASE	false // default

char readBuffer[DATA_SIZE];
char writeBuffer[DATA_SIZE];

uint32_t read_error = 0;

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

void init() {

	to_computer("Intmem test!\n");
	to_computer("There are differences in Cortex M0 and M4 architecture for internal FLASH memory!\n");
	to_computer("Try to compile and this example for multiple targets\n");

	char res = 0;

	for(i=0; i<DATA_SIZE; i++){
		writeBuffer[i] = i+0xAA;
	}

	res = IntMem::write_data(INTMEM_BEGIN, DATA_OFFSET, writeBuffer, DATA_SIZE);
	if(res){
		to_computer("Chyba zapisu\n");
	}

	res = IntMem::read_data(INTMEM_BEGIN, DATA_OFFSET, readBuffer, DATA_SIZE);

	for(i=0; i<DATA_SIZE; i++){
		if(writeBuffer[i]!=readBuffer[i]) read_error++;
	}

	to_computer("Test done (%d errors).\n", read_error);
}

void loop(){
	to_computer("test done\n");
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

