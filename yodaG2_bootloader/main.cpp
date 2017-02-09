#include "mbed.h"
#include "ByzanceSpi.h"
#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"
#include "build_datetime.h"
#include "support_functions.h"
#include "yodaG2_bootloader_commands.h"
#include "yodaG2_bootloader_defaults.h"
#include "yodaG2_bootloader_version.h"
#include "Watchdog.h"

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	3000

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

typedef enum
{
	BOOTLOADER_MODE_UNKNOWN		= 0x00,
	BOOTLOADER_MODE_FLASH		= 0x01,
	BOOTLOADER_MODE_RESTORE		= 0x02,
	BOOTLOADER_MODE_COMMANDS	= 0x03,
	BOOTLOADER_MODE_JUMP		= 0x04
} BootloaderMode_TypeDef;

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void jump(void);
void bootloader_end();
void command_mode();

/*
 * VARIABLES
 */
char manID		= 0;
char memType	= 0;
char memCap 	= 0;

uint32_t numOfProgramPages = 0;
uint32_t flashFlag = 0;
uint32_t flag_autobackup = 0;
uint32_t program_size_new = 0;
uint32_t program_size_actual = 0;

/*
 * Promenna, ktera identifikuje, jestli bootloader bude vypisovat info do terminalu, nebo ne
 */
uint32_t bootloader_report = 0;

/*
 * Promenna, ktera identifikuje, jestli je device nakonfigurovany, nebo ne
 */
uint32_t configured = 0;

// read and write buffer from external flash
char ext_memory_buffer[SPIFLASH_SUBSECTOR_SIZE];

uint32_t i = 0;
uint32_t j = 0;

/*
 * CONSTRUCTORS
 */
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

//SPIFLASH extflash(PC_3, PC_2, PB_10, PD_7, 42000000);

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

DigitalIn usrBtn(USER_BUTTON);

// pointer na objekt externi pameti
ExtMem *extmem;
IntMem *intmem;


/*
 * TODO: pokud v tomto místě deklaruju nějaký RTOS thread,
 * tak po jumpu nepoběží druhý program
 * je třeba to nějak vyřešit
 */

/*
 * TODO:
 * v bootloaderu NEFUNGUJE TICKER ANI TIMER
 * resp. pokud cokoliv z toho byť už jenom deklaruju
 * (nemusím to ani definovat) např.
 * Ticker tick;
 * Timer tim;
 * BOOTLOADER NESKOČÍ DO DRUHÉ APLIKACE
 *
 * proto pokud chci měřit delay, zatím používám
 * HAL_GetTick();
 */

uint32_t tmp = 0;
uint32_t tmp32 = 0;

BootloaderMode_TypeDef mode;

string serialCmd;
volatile char incommingData = 0;

/*
 * serial RX interrupt callback
 */
void received_char() {

	static char c = 0;

	c = pc.getc();

	if(c=='\n'){
		incommingData = 1;
	} else if(c=='\r') {
		// ignoruje \r
	} else {
		serialCmd += c;
	}
}


int main() {

	ledRed = 1;
	ledSys = 0;
	ledGrn = 0;

	pc.baud(921600);

	char rc = 0;

	ByzanceSpi * _spi = new ByzanceSpi(Y17, Y14, Y16);

	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;
	/*
	SPI 1 - 42 MHz
	SPI 2 - 21 MHz -> extmem and NRF905 are connected to SPI2
	SPI 3 - 21 MHz

	Max frequency from datasheet
	extmem - 108 MHz
	nrf905 - 10 MHz

	There is not used nrf905 in bootloader -> SPI speed can be maximum - 21 MHz
	*/
	spi_settings.speed	 		= 21000000;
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

	rc = extmem->init(&spi_settings, _spi);
	if(rc) {
		pc.printf("**** Extmem init FAIL *****\n");
		while(1){
			ledRed=!ledRed;
			wait_ms(500);
		}
	}

	char mac_addr[64];

	/*
	 * SET DEFAULT VALUES
	 */
	// todo: mohly by se vypsat hodnoty, co se tu zmenily
	set_defaults(extmem);

	/*
	 * READ CONFIGURATION
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &bootloader_report, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &configured, EXTMEM_SIZEOF_CONFIGURED);

	/*
	 * BOOTLOADER START
	 */
	if(bootloader_report){
		pc.printf("***************************************************************\n");
		pc.printf("*\n");
		pc.printf("* ########  ##    ## ########    ###    ##    ##  ######  ########\n");
		pc.printf("* ##     ##  ##  ##       ##    ## ##   ###   ## ##    ## ##      \n");
		pc.printf("* ##     ##   ####       ##    ##   ##  ####  ## ##       ##      \n");
		pc.printf("* ########     ##       ##    ##     ## ## ## ## ##       ######  \n");
		pc.printf("* ##     ##    ##      ##     ######### ##  #### ##       ##      \n");
		pc.printf("* ##     ##    ##     ##      ##     ## ##   ### ##    ## ##      \n");
		pc.printf("* ########     ##    ######## ##     ## ##    ##  ######  ########\n");
		pc.printf("* \n");
		pc.printf("* Welcome to Byzance YODAG2 bootloader %c%d.%d.%d\n", BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
		pc.printf("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
		char full_id[32];
		get_full_id(full_id);
		pc.printf("* FULL ID is %s\n", full_id);
		get_mac_address(mac_addr);
		pc.printf("* MAC address is %s\n", mac_addr);
	}

	/*
	 * EXTERNAL FLASH CHECK
	 * TODO: udelat nejakou kontrolu, aby se vypsala chyba, pokud extmem nebude pripojena
	 */

	/*
	 * NOTE
	 * v normalnim firmware nemam sanci jak zjistit, jakou verzi,jake BUILD_ID a jaky BUILD_TIMESTAMP ma bootloader
	 * proto se tu tyto veci ulozi do externi pameti a v normalnim firmware se nactou
	 *
	 * funkce prvne ulozenou verzi nacte, zjisti jestli je shodna s binarkou a pokud ne, teprve potom ji aktualizuje
	 * usetri se tim zbytecne prepisy flashky, ktere by nastavaly pri kazdem restartu
	 *
	 * Version:
	 * BYTE 0 - ASCII ZNAK 'B' (0x42), u device 'b' (0x062)
	 * BYTE 1 - BOOTLOADER_VERSION_MAJOR
	 * BYTE 2 - BOOTLOADER_VERSION_MINOR
	 * BYTE 3 - BOOTLOADER_VERSION_SUBMINOR
	 *
	 * BUILD_ID:
	 * maximalne EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID ASCII znaku
	 *
	 * BUILD_TIMESTAMP:
	 * unix timestamp, kdy byl bootloader vybuildeny
	 */

	/*
	 * BOOTLOADER_VERSION
	 */
	char bootloader_version[4];
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
	if((bootloader_version[0]!=BOOTLOADER_VERSION_NAME) || (bootloader_version[1]!=BOOTLOADER_VERSION_MAJOR) || (bootloader_version[2]!=BOOTLOADER_VERSION_MINOR) || (bootloader_version[3]!=BOOTLOADER_VERSION_PATCH)){
		if(bootloader_report){
			pc.printf("* VERSION update:\n");
			pc.printf("* -prev: %c%d.%d.%d\n", bootloader_version[0], bootloader_version[1], bootloader_version[2], bootloader_version[3]);
			pc.printf("* -new : %c%d.%d.%d\n", BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
		}
		bootloader_version[0]=BOOTLOADER_VERSION_NAME;
		bootloader_version[1]=BOOTLOADER_VERSION_MAJOR;
		bootloader_version[2]=BOOTLOADER_VERSION_MINOR;
		bootloader_version[3]=BOOTLOADER_VERSION_PATCH;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
	}

	/*
	 * BOOTLOADER BUILD ID == BOOTLOADER VERSION
	 */

	char build_id_expected[64];
	sprintf(build_id_expected, "%c%d.%d.%d", BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);

	char build_id_saved[64]; // todo define
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, build_id_saved, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
	if(strcmp(build_id_saved, build_id_expected)!=0){
		if(bootloader_report){
			pc.printf("* BUILD_ID update:\n");
			pc.printf("* -prev: %s\n", build_id_saved);
			pc.printf("* -new : %s\n", build_id_expected);
		}
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_BUILD_ID, build_id_expected, EXTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
	}

	/*
	 * AUTO BACKUP
	 */

	// nacte si autobackup flag
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &flag_autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

	if(bootloader_report){
		pc.printf("* Autobackup: \t");
		if(flag_autobackup)	{
			pc.printf("ON\n");
		 }else {
			pc.printf("OFF\n");
		}
	}

	/*
	 * PREVIOUS LAUNCH CHECK
	 */
	tmp32 = 0;
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_LAUNCHED, &tmp32, EXTMEM_SIZEOF_LAUNCHED);
	if(bootloader_report){
		pc.printf("* Prev. launch: \t");

		// launch == true means app launch was unsuccessful

		if(tmp32){
			pc.printf("ERROR\n");

			if(flag_autobackup){
				// todo: pokud je zapnuty autobackup -> mode restore
			} else {
				command_mode();
			}

		} else {
			pc.printf("OK\n");
		}
	}

	/*
	 * BOOTLOADER START
	 */

	if(!configured) command_mode();

	if(usrBtn){

		uint32_t start = HAL_GetTick();

		// dokud držím tlačítko, program čeká
		while(usrBtn){

			// po BOOTLOADER_MODE_COMMANDS_DELAY_MS
			// milisekundách se přepneme do módu příkazů
			if((HAL_GetTick()-start)>BOOTLOADER_MODE_COMMANDS_DELAY_MS){
				// zhasnu ledku, abych věděl, že už jsem v módu příkazů
				// po puštění tlačítka ju zase zapnu, aby bylo jasné, že jsem v bootloaderu
				ledRed = 0;
				mode = BOOTLOADER_MODE_COMMANDS;

			} else {
				// defaultně jsme v módu obnovení
				mode = BOOTLOADER_MODE_RESTORE;
			}
		}

		if(mode == BOOTLOADER_MODE_COMMANDS){

	        command_mode();

		} else if(mode == BOOTLOADER_MODE_RESTORE){
			if(bootloader_report){
				pc.printf("* Mode: \t\tRESTORE\n");
			}
		}

	} else {
		mode = BOOTLOADER_MODE_FLASH;
		if(bootloader_report){
			pc.printf("* Mode: \t\tFLASH\n");
		}
	}

	/*
	 * FLAGS READING
	 */

	if(mode==BOOTLOADER_MODE_FLASH){
		// reads out settings
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);

		if(bootloader_report){
			pc.printf("* Flash flag: \t");
		}

		// flash flag is PRESENT
		// flashing will follow
		if(flashFlag == 1)
		{
			if(bootloader_report){
				pc.printf("PRESENT\n");
			}
		}

		// flash flag is MISSING
		// jump to application address defined in APPLICATION_ADDRESS
		else
		{
			if(bootloader_report){
				pc.printf("MISSING\n");
			}
			bootloader_end();
		}
	}

	/*
	 * MCU FLASH
	 */

	// reads out future program size from external flash
	if(mode == BOOTLOADER_MODE_FLASH){
		if(bootloader_report){
			pc.printf("* FLASH pending program size:\n");
		}
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BINARY_SIZE, &program_size_new, EXTMEM_SIZEOF_BINARY_SIZE);
	} else if(mode == BOOTLOADER_MODE_RESTORE){
		if(bootloader_report){
			pc.printf("* RESTORE pending program size:\n");
		}
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, &program_size_new, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);
	}

	if(bootloader_report){
		pc.printf("* (hex) %08X (bytes)\n", program_size_new);
		pc.printf("* (dec) %08d (bytes)\n", program_size_new);
		pc.printf("* MCU FLASH size:\n");
		pc.printf("* (hex)0x%08X (bytes)\n", (USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS));
		pc.printf("* (dec)0x%08d (bytes)\n", (USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS));
	}

	// if requested program size is bigger than MCU size
	// jump to application address defined in APPLICATION_ADDRESS
	if(bootloader_report){
		pc.printf("* Program size: \t");
	}

	// programSize is not set
	if(program_size_new == 0x00000000)
	{
		if(bootloader_report){
			pc.printf("ERROR\n");
		}
		bootloader_end();
	}

	// external memory is erased
	else if(program_size_new == 0xFFFFFFFF)
	{
		if(bootloader_report){
			pc.printf("ERROR\n");
		}
		bootloader_end();
	}

	// future program size must be equal od smaller than MCU application sector
	else if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)>=(uint32_t)(program_size_new))
	{
		if(bootloader_report){
			pc.printf("OK\n");
		}
	}

	// everything is OK
	else
	{
		if(bootloader_report){
			pc.printf("BIG\n");
		}
		bootloader_end();
	}

	/*
	 * CRC check
	 */

	/*
	if(mode==BOOTLOADER_MODE_FLASH){

		// načte si CRC programu, který bude přesunovat z externí flashky do MCU
		uint32_t program_crc_new_read = 0;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_FIRMWARE_CRC, &program_crc_new_read, EXTMEM_SIZEOF_YODA_FIRMWARE_SIZE);
		pc.printf("* FLASH pending program CRC should be:\t0x%08X\n", program_crc_new_read);

		// vypočítá si CRC programu, který bude přesunovat z externí flashky do MCU
		uint32_t program_crc_new_calculated = 0;
		uint32_t crc_counter = 0;

		uint32_t cnt = 0;
		cnt = program_size_new/SPIFLASH_SUBSECTOR_SIZE;
		if(program_size_new%SPIFLASH_SUBSECTOR_SIZE) cnt++;

		// čte po subsektorech
		for(i=0; i<cnt; i++){

			extmem->read_data(EXTPART_YODA_FIRMWARE, i*SPIFLASH_SUBSECTOR_SIZE, ext_memory_buffer, SPIFLASH_SUBSECTOR_SIZE);
			for(j=0; ((j<SPIFLASH_SUBSECTOR_SIZE)&&(crc_counter<program_size_new)); j++){
				program_crc_new_calculated+=ext_memory_buffer[j];
				crc_counter++;
			}

			ledGrn = !ledGrn;
		}

		pc.printf("* FLASH pending program CRC (calculated):\t0x%08X\n", program_crc_new_calculated);
	}
	*/

	if((flag_autobackup)&&(mode==BOOTLOADER_MODE_FLASH)){

		if(bootloader_report){
			pc.printf("***************************************************************\n");
			pc.printf("* BACKUP process start\n");
			pc.printf("***************************************************************\n");
		}

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MCU_FIRMWARE_SIZE, &program_size_actual, EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE);

		// MCU program size is not set -> assume to full MCU flash size
		if((program_size_actual == 0x00000000)||(program_size_actual == 0xFFFFFFFF))
		{
			if(bootloader_report){
				pc.printf("* MCU program size not set (%d).\n", program_size_actual);
				pc.printf("* Skipping backup.\n", program_size_actual);
			}
		}

		else if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)<(uint32_t)(program_size_actual))
		{
			if(bootloader_report){
				pc.printf("* MCU program size TOO BIG (%08X)\n", program_size_actual);
			}

			bootloader_end();
		}

		// everything is OK
		else
		{

			if(bootloader_report){
				pc.printf("* Backing up %8d bytes from MCU to ext flash\n", program_size_actual);
			}

			// bude načítat firmware z procesoru po 4 KiB stránkách
			// a zapisovat je tak do externí paměti.
			// Je to nejrychlejší, protože subsector má 4KiB.
			uint8_t fwbuffer[SPIFLASH_SUBSECTOR_SIZE];

			uint32_t cnt = 0;
			cnt = program_size_actual/SPIFLASH_SUBSECTOR_SIZE;
			if(program_size_actual%SPIFLASH_SUBSECTOR_SIZE) cnt++;

			for(i=0; i<cnt; i++){

				for(j=0; j<SPIFLASH_SUBSECTOR_SIZE; j++){
					fwbuffer[j] = *(uint8_t *)(APPLICATION_ADDRESS + i*SPIFLASH_SUBSECTOR_SIZE + j);
				}

				extmem->write_data(EXTPART_YODA_BACKUP, (uint32_t)(i*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);

				if(bootloader_report){
					// po 0. průchodu je zapsáno SPIFLASH_SUBSECTOR_SIZE,
					// proto se jeden SPIFLASH_SUBSECTOR_SIZE přičítá do zobrazení
					pc.printf("* Backed up %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE + SPIFLASH_SUBSECTOR_SIZE);
				}

				ledGrn = !ledGrn;
			}

			// tu se zapíše do externí flashky, jak velký je backup firmware
			extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_YODA_BACKUP_SIZE, &program_size_actual, EXTMEM_SIZEOF_YODA_BACKUP_SIZE);

			if(bootloader_report){
				pc.printf("* Succesfully backed up %8d bytes\n", program_size_actual);
			}

		}
	} // konec autobackup

	if(bootloader_report){
		pc.printf("***************************************************************\n");
		if(mode == BOOTLOADER_MODE_FLASH){
			pc.printf("* FLASH process start\n");
		} else if (mode == BOOTLOADER_MODE_RESTORE){
			pc.printf("* RESTORE process start\n");
		}
		pc.printf("***************************************************************\n");
	}

	/*
	 * MCU ERASING
	 */
	if(bootloader_report){
		pc.printf("* MCU erasing\n");
	}

	// erase MCU memory for future application
	intmem->erase((uint32_t)APPLICATION_ADDRESS, (uint32_t)(APPLICATION_ADDRESS + program_size_new));

	if(bootloader_report){
		pc.printf("* MCU erased\n");
	}

	/*
	 * FIRMWARE COPY FROM EXT FLASH TO MCU
	 */

	if(bootloader_report){
		if(mode==BOOTLOADER_MODE_FLASH){
			pc.printf("* Copying %8d bytes from external flash to MCU\n", program_size_new);
		} else if(mode==BOOTLOADER_MODE_RESTORE){
			pc.printf("* Restoring %8d bytes from external flash to MCU\n", program_size_new);
		}
	}

	uint32_t cnt = 0;
	cnt = program_size_new/SPIFLASH_SUBSECTOR_SIZE;
	if(program_size_new%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	for(i=0; i<cnt; i++){

		// reads out one page from external flash
		if(mode==BOOTLOADER_MODE_FLASH){
			extmem->read_data(EXTPART_BINARY, i*SPIFLASH_SUBSECTOR_SIZE, ext_memory_buffer, SPIFLASH_SUBSECTOR_SIZE);
		} else {
			extmem->read_data(EXTPART_YODA_BACKUP, i*SPIFLASH_SUBSECTOR_SIZE, ext_memory_buffer, SPIFLASH_SUBSECTOR_SIZE);
		}

		//intmem->write((uint32_t)(APPLICATION_ADDRESS + i*SPIFLASH_SUBSECTOR_SIZE), (uint8_t*)ext_memory_buffer, SPIFLASH_SUBSECTOR_SIZE);

		intmem->write_data((uint32_t)APPLICATION_ADDRESS, i*SPIFLASH_SUBSECTOR_SIZE, (uint8_t*)ext_memory_buffer, SPIFLASH_SUBSECTOR_SIZE, 0);

		if(bootloader_report){
			if(mode == BOOTLOADER_MODE_FLASH){
				// po 0. průchodu je zapsáno SPIFLASH_SUBSECTOR_SIZE,
				// proto se jeden SPIFLASH_SUBSECTOR_SIZE přičítá do zobrazení
				pc.printf("* Copied %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE + SPIFLASH_SUBSECTOR_SIZE);
			} else  {
				// po 0. průchodu je zapsáno SPIFLASH_SUBSECTOR_SIZE,
				// proto se jeden SPIFLASH_SUBSECTOR_SIZE přičítá do zobrazení
				pc.printf("* Restored %8d KiB\n", i*SPIFLASH_SUBSECTOR_SIZE + SPIFLASH_SUBSECTOR_SIZE);
			}
		}
		ledGrn = !ledGrn;

	}

	/*
	 * FLAGS SETTING
	 */

	// update program size
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MCU_FIRMWARE_SIZE, &program_size_new, EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE);
	if(bootloader_report){
		pc.printf("* New MCU program size is %d bytes\n", program_size_new);
	}

	// set launched flag
	tmp32 = 1;
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_LAUNCHED, &tmp32, EXTMEM_SIZEOF_LAUNCHED);

	if(bootloader_report){
		pc.printf("* Flag 'launched' set\n");
	}

	flashFlag = 0;
	program_size_new = 0;

	if(mode==BOOTLOADER_MODE_FLASH){
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, &flashFlag, EXTMEM_SIZEOF_FLASHFLAG);
		if(bootloader_report){
			pc.printf("* Flash flag:\tERASED\n");
			pc.printf("* Flashing \tDONE\n");
		}
	} else if(mode==BOOTLOADER_MODE_RESTORE){
		if(bootloader_report){
			pc.printf("* Restore \tDONE\n");
		}
	}

	//HAL_NVIC_SystemReset(); // TODO: možná to může zvýšit spolehlivost nabíhání eth
	bootloader_end();

	// sem by se to nikdy nemělo dostat ;)
	while(1);

}

void bootloader_end(){

    /*
     * standardně pokud naformátuju paměť a za bootloaderem
     * není žádná další aplikace, tak má app_data hodnotu 0x00000000
     *
     * v normálním případě je tam číslo 0x20020000 (kdoví, jestli se na to můžeme spolehnout)
     */

	uint32_t app_data = *(uint32_t *)(APPLICATION_ADDRESS);
    if(app_data == 0xFFFFFFFF){
    	pc.printf("* Main APP: \tMISSING\n");
    	command_mode();
    } else {
    	pc.printf("* Main APP: \tPRESENT\n");
    }

	/*
	 * Watchdog enable
	 */
    Watchdog wd;
    wd.configure(15.0);
    pc.printf("* Watchdog enabled and configured to 15 seconds\n");

	if(bootloader_report){
		pc.printf("* Jump to 0x%08X\n", APPLICATION_ADDRESS);
		pc.printf("***************************************************************\n");
	}

	ledRed = 0;
	ledSys = 0;
	ledGrn = 0;

	wait_ms(10);

	jump();
}

void command_mode(){
	// zase zapnu ledku
	ledRed = 1;

	pc.printf("* Mode: COMMANDS\n");

	pc.printf("Now you can type serial commands.\n");
	pc.printf("Type '%s' for help\n", BOOTLOADER_COMMAND_HELP);

	// serial received char interrupt attach
    pc.attach(&received_char);

	while(1){

		if(incommingData){

			//set_of_commands();
			process_command(extmem, pc, ledSys, serialCmd);

			incommingData = 0;
			serialCmd.clear();
		}
	}
}

void jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (APPLICATION_ADDRESS + 4);
    JumpToApplication = (pFunction) JumpAddress;

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) APPLICATION_ADDRESS);

    /*
     * pokud tu vypnu interrupty
     * nenabehne druha aplikace !!!
     */

    //__disable_irq();

    /*
	NVIC_DisableIRQ(RCC_IRQn);
	NVIC_DisableIRQ(TIM1_BRK_TIM9_IRQn);
	NVIC_DisableIRQ(TIM1_UP_TIM10_IRQn);
	NVIC_DisableIRQ(TIM1_TRG_COM_TIM11_IRQn);
	NVIC_DisableIRQ(TIM1_CC_IRQn);
	NVIC_DisableIRQ(TIM2_IRQn);
	NVIC_DisableIRQ(TIM3_IRQn);
	NVIC_DisableIRQ(TIM4_IRQn);
	NVIC_DisableIRQ(TIM5_IRQn);
	NVIC_DisableIRQ(TIM6_DAC_IRQn);
	NVIC_DisableIRQ(TIM7_IRQn);
	*/



    JumpToApplication();
}
