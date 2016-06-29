/*
 * DEFINITIONS
 */

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

/*
#ifndef SPIFLASH_NAME
#define SPIFLASH_NAME N25Q064A
#endif
*/

#define DEBUG_ENABLED

#include "mbed.h"

#if 0
#include "byzance.h"
#endif

//#include "rtos.h"
#include "extmem.h"
#include "extmem_config.h"
#include "intmem.h"

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void Jump(void);
void Bootloader_End();

/*
 * VARIABLES
 */
char manID		= 0;
char memType	= 0;
char memCap 	= 0;

uint32_t numOfProgramPages = 0;
uint32_t flashFlag = 0;
uint32_t programSize = 0;

// read and write buffer from external flash
char extflashBuffer[SPIFLASH_PAGE_SIZE];

uint32_t i = 0;
uint32_t j = 0;

/*
 * CONSTRUCTORS
 */
#ifdef DEBUG_ENABLED
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

//SPIFLASH extflash(PC_3, PC_2, PB_10, PD_7, 42000000);

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

/*
 * TODO: problém je v tom, že pokud v tomto místě vyrobím nějaký RTOS thread,
 * tak po jumpu nepoběží druhý program
 * je třeba to nějak vyřešit
 */

uint32_t tmp = 0;

int main() {

	//Thread threadPwm(threadLedPwm);

	ledRed = 1;

	#ifdef DEBUG_ENABLED
	pc.baud(115200);
	#endif

	external_spiflash spi_settings;
	// 84MHz because MCU speed is 168 MHz;
	// maximum frequency for ext memory is 108 MHz
	spi_settings.speed	 		= 84000000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;

	ExtMem extmem(spi_settings);

	/*
	 * BOOTLOADER START
	 */
	#ifdef DEBUG_ENABLED
	pc.printf("***************************************************************\n");
	pc.printf("*    Welcome to Byzance bootloader v0.2\n");
	pc.printf("***************************************************************\n");
	#endif

	/*
	 * EXTERNAL FLASH CHECK
	 */

	//extflash.get_jedec_id(&manID, &memType, &memCap);

	/*
	#ifdef DEBUG_ENABLED
	pc.printf("* External flash: \t");
	#endif

	// external flash reading is not zero
	// this is OK
	if((manID!=0x00)&&(memType!=0x00)&&(memCap!=0x00))
	{
		#ifdef DEBUG_ENABLED
		//pc.printf("manID = %X, memType = %X, memCap = %X\n", manID, memType, memCap);
		pc.printf("OK\n");
		#endif
	}

	// external flash is not responing
	// jump to application address defined in APPLICATION_ADDRESS
	else
	{
		#ifdef DEBUG_ENABLED
		pc.printf("ERROR\n");
		#endif

		Bootloader_End();
	}
	*/

	/*
	 * FLAGS READING
	 */

	// reads out settings
	extmem.read_data(PART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);

	#ifdef DEBUG_ENABLED
	pc.printf("* Flash flag: \t");
	#endif

	// flash flag is PRESENT
	// flashing will follow
	if(flashFlag == 1)
	{
		#ifdef DEBUG_ENABLED
		pc.printf("PRESENT\n");
		#endif
	}

	// flash flag is MISSING
	// jump to application address defined in APPLICATION_ADDRESS
	else
	{
		#ifdef DEBUG_ENABLED
		pc.printf("MISSING\n");
		#endif
		Bootloader_End();
	}

	/*
	 * MCU FLASH
	 */

	// reads out future program size from external flash
	extmem.read_data(PART_CONFIG, EXTMEM_OFFSET_NORMAL_FIRMWARE_SIZE, &programSize, EXTMEM_SIZEOF_NORMAL_FIRMWARE_SIZE);

	#ifdef DEBUG_ENABLED
	pc.printf("* Program size:\n");
	pc.printf("* (hex) %08X (bytes)\n", programSize);
	pc.printf("* (dec) %08d (bytes)\n", programSize);
	pc.printf("* MCU FLASH size:\n");
	pc.printf("* (hex)0x%08X (bytes)\n", (USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS));
	pc.printf("* (dec)0x%08d (bytes)\n", (USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS));
	#endif

	// if requested program size is bigger than MCU size
	// jump to application address defined in APPLICATION_ADDRESS
	#ifdef DEBUG_ENABLED
	pc.printf("* Program size: \t");
	#endif
	if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)>=(uint32_t)(programSize))
	{
		#ifdef DEBUG_ENABLED
		pc.printf("OK\n");
		#endif
	}
	else
	{
		#ifdef DEBUG_ENABLED
		pc.printf("BIG\n");
		#endif
		Bootloader_End();
	}

	#ifdef DEBUG_ENABLED
	pc.printf("***************************************************************\n");
	pc.printf("* Flashing process start\n");
	pc.printf("***************************************************************\n");
	#endif

	/*
	 * MCU ERASING
	 */
	#ifdef DEBUG_ENABLED
	pc.printf("* MCU erasing\n");
	#endif

	// erase MCU memory for future application
	FLASH_If_Erase((uint32_t)APPLICATION_ADDRESS, (uint32_t)(APPLICATION_ADDRESS + programSize));

	#ifdef DEBUG_ENABLED
	pc.printf("* MCU erased\n");
	#endif

	/*
	 * FIRMWARE COPY FROM EXT FLASH TO MCU
	 */

	// how many pages from external flash will be used
	numOfProgramPages = (uint32_t)(programSize/SPIFLASH_PAGE_SIZE);
	// round up number of external pages
	if(programSize%SPIFLASH_PAGE_SIZE) numOfProgramPages++;

	#ifdef DEBUG_ENABLED
	pc.printf("* Copying %04d pages from external flash to MCU\n", numOfProgramPages);
	#endif

	for(i=0; i<numOfProgramPages; i++){

		// reads out one page from external flash
		//extflash.read((i*SPIFLASH_PAGE_SIZE), extflashBuffer, SPIFLASH_PAGE_SIZE);
		extmem.read_data(PART_NORMALFIRMWARE, i*SPIFLASH_PAGE_SIZE, extflashBuffer, SPIFLASH_PAGE_SIZE);

		// writes one page to MCU
		FLASH_If_Write((uint32_t)(APPLICATION_ADDRESS + i*SPIFLASH_PAGE_SIZE), (uint32_t*)extflashBuffer, (uint32_t)(SPIFLASH_PAGE_SIZE/(uint32_t)sizeof(uint32_t)));

		// every 25th message is displayed
		if(!(i%25))
		{
			#ifdef DEBUG_ENABLED
			pc.printf("* page %04d \tDONE\n", i);
			#endif
			ledGrn = !ledGrn;
		}

	}

	/*
	 * FLAGS ERASING
	 */
	// reads out the last page of external flash
	//extflash.read(0x00600000, extflashBuffer, SPIFLASH_PAGE_SIZE);

	flashFlag = 0;
	programSize = 0;

	//memcpy(extflashBuffer+EXTMEM_OFFSET_FLASHFLAG, &flashFlag, sizeof(uint32_t));
	//memcpy(extflashBuffer+EXTMEM_OFFSET_NORMAL_FIRMWARE_SIZE, &programSize, sizeof(uint32_t));

	//extflash.write(0x00600000, extflashBuffer, SPIFLASH_PAGE_SIZE);

	extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);
	extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_NORMAL_FIRMWARE_SIZE, &programSize, EXTMEM_SIZEOF_NORMAL_FIRMWARE_SIZE);

	#ifdef DEBUG_ENABLED
	pc.printf("* Flash flag:\tERASED\n");
	pc.printf("* Program size:\tERASED\n");
	#endif

	/*
	 * FLASHING DONE, jump to main application
	 */
	#ifdef DEBUG_ENABLED
	pc.printf("* Flashing \tDONE\n");
	#endif

	//HAL_NVIC_SystemReset(); // TODO: možná to může zvýšit spolehlivost nabíhání eth
	Bootloader_End();

	while(1);

}

void Bootloader_End(){

	#ifdef DEBUG_ENABLED
	pc.printf("* Jumping to main app (addr 0x%08X)\n", APPLICATION_ADDRESS);
	pc.printf("***************************************************************\n");

	ledRed = 0;
	ledGrn = 0;

	wait_ms(10);
	#endif

	Jump();
}

void Jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (APPLICATION_ADDRESS + 4);
    JumpToApplication = (pFunction) JumpAddress;

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) APPLICATION_ADDRESS);

    JumpToApplication();
}
