/*
 * DEFINITIONS
 */

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

typedef enum
{
	BOOTLOADER_MODE_MAIN	= 0x00,
	BOOTLOADER_MODE_BACKUP	= 0x01
} BootloaderMode_TypeDef;

#define DEBUG_ENABLED

#include "mbed.h"

#if 0
#include "byzance.h"
#endif

//#include "rtos.h"
#include "extmem.h"
#include "extmem_config.h"
#include "intmem.h"
#include "build_datetime.h"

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
uint32_t flag_autobackup = 0;
uint32_t programSize = 0;
uint32_t MCUprogramSize = 0;

// read and write buffer from external flash
char extflashBuffer[SPIFLASH_SUBSECTOR_SIZE];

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

DigitalIn usrBtn(USER_BUTTON);

/*
 * TODO: problém je v tom, že pokud v tomto místě vyrobím nějaký RTOS thread,
 * tak po jumpu nepoběží druhý program
 * je třeba to nějak vyřešit
 */

uint32_t tmp = 0;

BootloaderMode_TypeDef mode = BOOTLOADER_MODE_MAIN;

uint32_t extmem_firmware_offset = 0;
uint32_t extmem_firmware_sizeof = 0;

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
	pc.printf("*    Welcome to Byzance bootloader v0.3\n");
	pc.printf("*    Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", BUILD_DAY, BUILD_MONTH, BUILD_YEAR_LEN4, BUILD_HOUR, BUILD_MINUTE, BUILD_SECOND);
	pc.printf("***************************************************************\n");
	#endif

	/*
	 * EXTERNAL FLASH CHECK
	 */

	//
	//MCUprogramSize = 123456;
	//extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_MCU_FIRMWARE_SIZE, &MCUprogramSize, EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE);

	#ifdef DEBUG_ENABLED
	pc.printf("* Firmware mode: \t");
	#endif

	if(usrBtn){

		mode = BOOTLOADER_MODE_BACKUP;

		#ifdef DEBUG_ENABLED
		pc.printf("BACKUP\n");
		#endif

		extmem_firmware_offset	= EXTMEM_OFFSET_BACKUP_FIRMWARE_SIZE;
		extmem_firmware_sizeof 	= EXTMEM_SIZEOF_BACKUP_FIRMWARE_SIZE;

	} else {

		mode = BOOTLOADER_MODE_MAIN;
		#ifdef DEBUG_ENABLED
		pc.printf("MAIN\n");
		#endif

		extmem_firmware_offset	= EXTMEM_OFFSET_MAIN_FIRMWARE_SIZE;
		extmem_firmware_sizeof 	= EXTMEM_SIZEOF_MAIN_FIRMWARE_SIZE;

		//flag_autobackup = 1;
		//extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &flag_autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
		extmem.read_data(PART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &flag_autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

		#ifdef DEBUG_ENABLED
		pc.printf("* Autobackup: \t");
		#endif

		// autobackup is ON
		if(flag_autobackup == 1)
		{
			#ifdef DEBUG_ENABLED
			pc.printf("ON\n");
			#endif
		}

		// autobackup is OFF
		else
		{
			#ifdef DEBUG_ENABLED
			pc.printf("OFF\n");
			#endif
		}
	}

	/*
	 * FLAGS READING
	 */

	if(mode==BOOTLOADER_MODE_MAIN){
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
	}

	/*
	 * MCU FLASH
	 */

	// reads out future program size from external flash
	extmem.read_data(PART_CONFIG, extmem_firmware_offset, &programSize, extmem_firmware_sizeof);

	#ifdef DEBUG_ENABLED
	if(mode==BOOTLOADER_MODE_MAIN){
		pc.printf("* MAIN program size:\n");
	} else {
		pc.printf("* BACKUP program size:\n");
	}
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

	// programSize is not set
	if(programSize == 0x00000000)
	{
		#ifdef DEBUG_ENABLED
		pc.printf("ERROR\n");
		#endif
		Bootloader_End();
	}

	// external memory is erased
	else if(programSize == 0xFFFFFFFF)
	{
		#ifdef DEBUG_ENABLED
		pc.printf("ERROR\n");
		#endif
		Bootloader_End();
	}

	// future program size is bigger than MCU application sector
	else if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)>=(uint32_t)(programSize))
	{
		#ifdef DEBUG_ENABLED
		pc.printf("OK\n");
		#endif
	}

	// everything is OK
	else
	{
		#ifdef DEBUG_ENABLED
		pc.printf("BIG\n");
		#endif
		Bootloader_End();
	}

	/*
	 * AUTO BACKUP
	 */

	if(flag_autobackup){

		#ifdef DEBUG_ENABLED
		pc.printf("***************************************************************\n");
		pc.printf("* BACKUP process start\n");
		pc.printf("***************************************************************\n");
		#endif

		extmem.read_data(PART_CONFIG, EXTMEM_OFFSET_MCU_FIRMWARE_SIZE, &MCUprogramSize, EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE);

		// MCU program size is not set
		if(MCUprogramSize == 0x00000000)
		{
			#ifdef DEBUG_ENABLED
			pc.printf("* MCU program size error (0x00000000)\n");
			#endif

			Bootloader_End();

		}

		// MCU program size is erased
		else if (MCUprogramSize == 0xFFFFFFFF)
		{
			#ifdef DEBUG_ENABLED
			pc.printf("* MCU program size error (0xFFFFFFFF)\n");
			#endif

			Bootloader_End();

		}

		else if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)<(uint32_t)(MCUprogramSize))
		{
			#ifdef DEBUG_ENABLED
			pc.printf("* MCU program size error (%08X)\n", MCUprogramSize);
			#endif

			Bootloader_End();
		}

		// everything is OK
		else
		{

			#ifdef DEBUG_ENABLED
			pc.printf("* Old firmware is %8d bytes big\n", MCUprogramSize);
			#endif

			// bude načítat firmware z procesoru po 4 KiB stránkách
			// a zapisovat je tak do externí paměti.
			// Je to nejrychlejší, protože subsector má 4KiB.
			uint8_t fwbuffer[SPIFLASH_SUBSECTOR_SIZE];

			uint32_t cnt = 0;
			cnt = MCUprogramSize/SPIFLASH_SUBSECTOR_SIZE;
			if(MCUprogramSize%SPIFLASH_SUBSECTOR_SIZE) cnt++;

			#ifdef DEBUG_ENABLED
			pc.printf("* Subsectors used: %d\n", cnt);
			#endif

			for(i=0; i<cnt; i++){

				for(j=0; j<SPIFLASH_SUBSECTOR_SIZE; j++){
					fwbuffer[j] = *(uint8_t *)(APPLICATION_ADDRESS + i*SPIFLASH_SUBSECTOR_SIZE + j);
				}

				extmem.write_data(PART_BACKUP_FIRMWARE, (uint32_t)(i*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);

				#ifdef DEBUG_ENABLED
				pc.printf("* Backed up %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE);
				#endif

				ledGrn = !ledGrn;
			}
		}

		// tu se zapíše do externí flashky, jak velký je backup firmware
		extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_BACKUP_FIRMWARE_SIZE, &MCUprogramSize, EXTMEM_SIZEOF_BACKUP_FIRMWARE_SIZE);
		pc.printf("* Backup firmware size updated to %8d bytes\n", MCUprogramSize);

	} // konec autobackup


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

	#ifdef DEBUG_ENABLED
	if(mode==BOOTLOADER_MODE_MAIN){
		pc.printf("* Copying %8d bytes from external flash to MCU\n", programSize);
	} else {
		pc.printf("* Recovering %8d bytes from external flash to MCU\n", programSize);
	}
	#endif

	/*
	// how many pages from external flash will be used
	numOfProgramPages = (uint32_t)(programSize/SPIFLASH_PAGE_SIZE);
	// round up number of external pages
	if(programSize%SPIFLASH_PAGE_SIZE) numOfProgramPages++;
	*/

	uint32_t cnt = 0;
	cnt = programSize/SPIFLASH_SUBSECTOR_SIZE;
	if(programSize%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	#ifdef DEBUG_ENABLED
	pc.printf("* Subsectors used: %d\n", cnt);
	#endif

	for(i=0; i<cnt; i++){

		// reads out one page from external flash
		if(mode==BOOTLOADER_MODE_MAIN){
			extmem.read_data(PART_MAIN_FIRMWARE, i*SPIFLASH_SUBSECTOR_SIZE, extflashBuffer, SPIFLASH_SUBSECTOR_SIZE);
		} else {
			extmem.read_data(PART_BACKUP_FIRMWARE, i*SPIFLASH_SUBSECTOR_SIZE, extflashBuffer, SPIFLASH_SUBSECTOR_SIZE);
		}

		// writes one page to MCU
		FLASH_If_Write((uint32_t)(APPLICATION_ADDRESS + i*SPIFLASH_SUBSECTOR_SIZE), (uint32_t*)extflashBuffer, (uint32_t)(SPIFLASH_SUBSECTOR_SIZE/(uint32_t)sizeof(uint32_t)));

		#ifdef DEBUG_ENABLED
		if(mode == BOOTLOADER_MODE_MAIN){
			pc.printf("* Copied %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE);
		} else  {
			pc.printf("* Recovered %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE);
		}
		#endif
		ledGrn = !ledGrn;

	}

	/*
	 * FLAGS ERASING
	 */

	// ulozi aktualni velikost binarky v MCU do externi pameti a vymaze vse ostatni
	extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_MCU_FIRMWARE_SIZE, &programSize, EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE);
	flashFlag = 0;
	programSize = 0;

	if(mode==BOOTLOADER_MODE_MAIN){
		extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);
		extmem.write_data(PART_CONFIG, EXTMEM_OFFSET_MAIN_FIRMWARE_SIZE, &programSize, EXTMEM_SIZEOF_MAIN_FIRMWARE_SIZE);
	}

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
