#include "mbed.h"
#include "byzance.h"
#include "IntMem.h"
#include "intmem_config.h"

// Comment or uncomment this
#define VERSION 1

#ifdef VERSION
	#define DEFINE_VERSION 1
#else
	#define DEFINE_VERSION 0
#endif

// compile this example with commented and uncommented define VERSION
// and change following number based on compiled .bin size (or little more to be safe)
#define FIRST_PROGRAM_SIZE	23000
#define SECOND_PROGRAM_SIZE 23000

// then upload this example to MCU to location
//INTPART_DEVICE_FIRMWARE	= (uint32_t)0x08010000, // begin of MCU flash + 64 KiB
//INTPART_BACKUP_FIRMWARE	= (uint32_t)0x08027800, // begin of MCU flash + 64 KiB + 94 KiB
 
Serial pc(SERIAL_TX, SERIAL_RX);

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

uint32_t program_size_actual;
uint32_t program_size_new;
uint32_t flash_flag;
uint32_t i;

int main() {

	pc.baud(115200);

	pc.printf("Testing program version #%d!\n", DEFINE_VERSION);

	program_size_actual = FIRST_PROGRAM_SIZE;
	program_size_new	= SECOND_PROGRAM_SIZE;
	flash_flag = 1;

	// ulozi velikost teto binarky do itnerni pameti
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &program_size_new, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE, &program_size_actual, INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE);

	// vyrobi fake flash flag
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_FLASHFLAG, &flash_flag, INTMEM_SIZEOF_FLASHFLAG);

	// zablika cervenou nebo zelenou ledkou
	for(i=0; i<20; i++){
		ledSys = 1;
		#ifdef VERSION
		ledRed = 1;
		#else
		ledGrn = 1;
		#endif

		wait_ms(200);

		ledSys = 0;
		#ifdef VERSION
		ledRed = 0;
		#else
		ledGrn = 0;
		#endif

		wait_ms(200);
	}

	pc.printf("Resetting...\n");
	wait_ms(100);

	HAL_NVIC_SystemReset();

	// sem by se program nikdy neměl dostat

	while(1){

	}

}
