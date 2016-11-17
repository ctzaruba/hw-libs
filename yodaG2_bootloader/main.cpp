/*
 * DEFINITIONS
 */

#define BOOTLOADER_VERSION_MAJOR	(uint8_t)0
#define BOOTLOADER_VERSION_MINOR	(uint8_t)4
#define BOOTLOADER_VERSION_SUBMINOR	(uint8_t)12

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	3000

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

typedef enum
{
	BOOTLOADER_MODE_FLASH		= 0x00,
	BOOTLOADER_MODE_RESTORE		= 0x01,
	BOOTLOADER_MODE_COMMANDS	= 0x02
} BootloaderMode_TypeDef;

//#define DEBUG_ENABLED

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#include "mbed.h"

#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"

#include "build_datetime.h"
#include "support_functions.h"
#include "DevList.h"

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void jump(void);
void bootloader_end();
void set_of_commands();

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

BootloaderMode_TypeDef mode;

char serialCmd[128];
int	serialCmdLen = 0;
char tmpBuffer[256];
volatile char incommingData = 0;
char c = 0;
int  cCnt = 0;

/*
 * serial RX interrupt callback
 */
void received_char() {
	c = pc.getc();
	if(c=='\n'){
		serialCmdLen = cCnt;
		cCnt = 0;
		incommingData = 1;
	} else if(c=='\r') {
		// ignoruje \r
	} else {
		serialCmd[cCnt] = c;
		cCnt++;
	}
}

int main() {

	ledRed = 1;
	ledSys = 0;
	ledGrn = 0;

	pc.baud(115200);

	external_spiflash spi_settings;
	// maximum frequency for ext memory is 108 MHz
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

	char rc = 0;

	rc = extmem->init(&spi_settings);
	if(rc) {
		pc.printf("**** Extmem init FAIL *****\n");
		while(1){
			ledRed=!ledRed;
			wait_ms(500);
		}
	}

	char mac_addr[64];

	/*
	 * Zjistí se, jestli má bootloader srat do terminálu informace, nebo je to vypnuté
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &bootloader_report, EXTMEM_SIZEOF_BOOTLOADER_REPORT);

	/*
	 * pokud nebyla externí flash nikdy nastavená, má hodnotu 0xFFFFFFFF
	 * v takovém případě chceme report vypnutý na 0
	 * v opačném případě se zapne na 1
	 */
	if(bootloader_report == 0xFFFFFFFF){
		bootloader_report = 0;
	} else if(bootloader_report > 1){
		bootloader_report = 1;
	}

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
		pc.printf("* Welcome to Byzance YODAG2 bootloader v%d.%d.%d\n", BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);
		pc.printf("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
		static char full_id[32];
		get_full_id(full_id);
		pc.printf("* FULL ID is %s\n", full_id);
		pc.printf("* Build ID is %s\n", TOSTRING(__BUILD_ID__));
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
	if((bootloader_version[0]!='B') || (bootloader_version[1]!=BOOTLOADER_VERSION_MAJOR) || (bootloader_version[2]!=BOOTLOADER_VERSION_MINOR) || (bootloader_version[3]!=BOOTLOADER_VERSION_SUBMINOR)){
		if(bootloader_report){
			pc.printf("* VERSION update:\n");
			pc.printf("* -prev: %c%d.%d.%d\n", bootloader_version[0], bootloader_version[1], bootloader_version[2], bootloader_version[3]);
			pc.printf("* -new : %c%d.%d.%d\n", 'B', BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);
		}
		bootloader_version[0]='B';
		bootloader_version[1]=BOOTLOADER_VERSION_MAJOR;
		bootloader_version[2]=BOOTLOADER_VERSION_MINOR;
		bootloader_version[3]=BOOTLOADER_VERSION_SUBMINOR;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, EXTMEM_SIZEOF_BOOTLOADER_VERSION);
	}

	/*
	 * BOOTLOADER START
	 */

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
			// zase zapnu ledku
			ledRed = 1;

			pc.printf("* Mode: COMMANDS\n");

			pc.printf("Now you can type serial commands.\n");
			pc.printf("Type 'help' for help\n");

			// serial received char interrupt attach
	        pc.attach(&received_char);

			while(1){

		    	if(incommingData){

		    		incommingData = 0;

		    		set_of_commands();

		    		serialCmdLen = 0;
		    	}
		    }

		} else if(mode == BOOTLOADER_MODE_RESTORE){
			if(bootloader_report){
				pc.printf("* Mode: RESTORE\n");
			}
		}

	} else {
		mode = BOOTLOADER_MODE_FLASH;
		if(bootloader_report){
			pc.printf("* Mode: FLASH\n");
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

	/*
	 * AUTO BACKUP
	 */

	// nacte si autobackup flag
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &flag_autobackup, EXTMEM_SIZEOF_AUTOBACKUP);

	if(bootloader_report){
		pc.printf("* Autobackup: \t");
	}

	// autobackup is ON
	if(flag_autobackup)
	{
		if(bootloader_report){
			pc.printf("ON\n");
		}
	}

	// autobackup is OFF
	else
	{
		if(bootloader_report){
			pc.printf("OFF\n");
		}
	}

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
	 * FLAGS ERASING
	 */

	// ulozi aktualni velikost binarky v MCU do externi pameti a vymaze vse ostatni
	extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MCU_FIRMWARE_SIZE, &program_size_new, EXTMEM_SIZEOF_MCU_FIRMWARE_SIZE);

	if(bootloader_report){
		pc.printf("* New MCU program size is %d bytes\n", program_size_new);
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
    	pc.printf("ERROR: There is no application on address 0x%08X\n", APPLICATION_ADDRESS);
    	pc.printf("waiting...\n");
    	ledRed = 0;
    	ledSys = 0;
    	ledGrn = 0;
    	while(1){
    		ledRed=!ledRed;
    		ledSys=!ledSys;
    		ledGrn=!ledGrn;
    		wait_ms(500);
    	}
    }

	if(bootloader_report){
		pc.printf("* Jumping to main app (addr 0x%08X)\n", APPLICATION_ADDRESS);
		pc.printf("***************************************************************\n");
	}

	ledRed = 0;
	ledSys = 0;
	ledGrn = 0;

	wait_ms(10);

	jump();
}

void set_of_commands(){

	uint32_t tmp32;

	// help
	if (strncmp(serialCmd, "help", 4) == 0){
		pc.printf("*** available commands ***\n");
		pc.printf("help\n");
		pc.printf("set_normal_mqtt_hostname=[ip addr or url]\n");
		pc.printf("get_normal_mqtt_hostname\n");
		pc.printf("set_normal_mqtt_port=[x]\n");
		pc.printf("get_normal_mqtt_port\n");
		pc.printf("set_backup_mqtt_hostname=[ip addr or url]\n");
		pc.printf("get_backup_mqtt_hostname\n");
		pc.printf("set_backup_mqtt_port=[x]\n");
		pc.printf("get_backup_mqtt_port\n");
		pc.printf("set_normal_mqtt_username=[x]; max 63 chars\n");
		pc.printf("set_normal_mqtt_password=[x]; max 63 chars\n");
		pc.printf("set_backup_mqtt_username=[x]; max 63 chars\n");
		pc.printf("set_backup_mqtt_password=[x]; max 63 chars\n");
		pc.printf("get_normal_mqtt_username\n");
		pc.printf("get_normal_mqtt_password\n");
		pc.printf("get_backup_mqtt_username\n");
		pc.printf("get_backup_mqtt_password\n");
		pc.printf("set_wifi_ssid=\n");
		pc.printf("get_wifi_ssid\n");
		pc.printf("set_wifi_username=\n");
		pc.printf("get_wifi_username\n");
		pc.printf("set_wifi_password=\n");
		pc.printf("get_wifi_password\n");
		pc.printf("clear_devlist_counter\n");
		pc.printf("get_devlist_counter\n");
		pc.printf("get_devlist_list\n");
		pc.printf("set_bootloader_report=[1/0]\n");
		pc.printf("get_bootloader_report\n");
		pc.printf("set_mac=[addr in format XX:XX:XX:XX:XX:XX]\n");
		pc.printf("get_mac\n");
		pc.printf("set_autobackup=[0/1]\n");
		pc.printf("get_autobackup\n");
		pc.printf("format_intmem\n");
		pc.printf("format_extmem\n");
		pc.printf("set_netsource=[0,1,...]\n");
		pc.printf("get_netsource\n");
		pc.printf("wifibridge=[x] (baudrate)\n");
		pc.printf("wifiprogram=[x] (baudrate)\n");
		pc.printf("get_list\n");
		pc.printf("restart\n");
		pc.printf("========================\n");

	// sets mqtt normal broker hostname
	} else if(strncmp(serialCmd, "set_normal_mqtt_hostname=", 25) == 0){

		strncpy(tmpBuffer, serialCmd+25, (serialCmdLen-25));
		tmpBuffer[(serialCmdLen-25)] = '\0'; // terminační nula

		pc.printf("mqtt_hostname=%s\n", tmpBuffer);

		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
		pc.printf("normal_mqtt_hostname save succesfull\n");
		pc.printf("========================\n");

	// prints mqtt broker ip address
	} else if(strncmp(serialCmd, "get_normal_mqtt_hostname", 24) == 0){

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
		pc.printf("normal_mqtt_hostname=%s\n", tmpBuffer);
		pc.printf("========================\n");

	// mqtt port is expected as a number
	} else if (strncmp(serialCmd, "set_normal_mqtt_port=", 21) == 0) {

		strncpy(tmpBuffer, serialCmd+21, (serialCmdLen-21));
		tmpBuffer[(serialCmdLen-21)] = '\0'; // terminační nula
		tmp32 = atoi(tmpBuffer);
		pc.printf("normal_mqtt_port=%d\n", tmp32);

		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
		pc.printf("normal_mqtt_port save succesfull\n");
		pc.printf("========================\n");

	// shows saved mqtt port
	} else if(strncmp(serialCmd, "get_normal_mqtt_port", 20) == 0){

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
		pc.printf("normal_mqtt_port=%d\n", tmp32);
		pc.printf("========================\n");

	// sets mqtt normal broker hostname
	} else if(strncmp(serialCmd, "set_backup_mqtt_hostname=", 25) == 0){

		strncpy(tmpBuffer, serialCmd+25, (serialCmdLen-25));
		tmpBuffer[(serialCmdLen-25)] = '\0'; // terminační nula

		pc.printf("backup_mqtt_hostname=%s\n", tmpBuffer);

		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME, tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_HOSTNAME);
		pc.printf("backup_mqtt_hostname save succesfull\n");
		pc.printf("========================\n");

	// prints mqtt broker ip address
	} else if(strncmp(serialCmd, "get_backup_mqtt_hostname", 18) == 0){

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_HOSTNAME);
		pc.printf("backup_mqtt_hostname=%s\n", tmpBuffer);
		pc.printf("========================\n");

	// mqtt port is expected as a number
	} else if (strncmp(serialCmd, "set_backup_mqtt_port=", 21) == 0) {

		strncpy(tmpBuffer, serialCmd+21, (serialCmdLen-21));
		tmpBuffer[(serialCmdLen-21)] = '\0'; // terminační nula
		tmp32 = atoi(tmpBuffer);
		pc.printf("backup_mqtt_port=%d\n", tmp32);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT);
		pc.printf("backup_mqtt_port save succesfull\n");
		pc.printf("========================\n");

	// shows saved mqtt port
	} else if(strncmp(serialCmd, "get_backup_mqtt_port", 20) == 0){

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT);
		pc.printf("backup_mqtt_port=%d\n", tmp32);
		pc.printf("========================\n");

	// mqtt normal broker username, max 63 chars
	} else if (strncmp(serialCmd, "set_normal_mqtt_username=", 25) == 0) {
		strncpy(tmpBuffer, serialCmd+25, (serialCmdLen-25));
		tmpBuffer[(serialCmdLen-25)] = '\0'; // terminační nula
		pc.printf("normal_mqtt_username=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
		pc.printf("normal_mqtt_username save succesfull\n");
		pc.printf("========================\n");

	// mqtt normal broker username, max 63 chars
	} else if (strncmp(serialCmd, "set_normal_mqtt_password=", 25) == 0) {

		strncpy(tmpBuffer, serialCmd+25, (serialCmdLen-25));
		tmpBuffer[(serialCmdLen-25)] = '\0'; // terminační nula
		pc.printf("normal_mqtt_password=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);
		pc.printf("normal_mqtt_password save succesfull\n");
		pc.printf("========================\n");

	// mqtt backup broker username, max 63 chars
	} else if (strncmp(serialCmd, "set_backup_mqtt_username=", 25) == 0) {

		strncpy(tmpBuffer, serialCmd+25, (serialCmdLen-25));
		tmpBuffer[(serialCmdLen-25)] = '\0'; // terminační nula
		pc.printf("backup_mqtt_username=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_USERNAME);
		pc.printf("backup_mqtt_username save succesfull\n");
		pc.printf("========================\n");

	// mqtt backup broker username, max 63 chars
	} else if (strncmp(serialCmd, "set_backup_mqtt_password=", 25) == 0) {

		strncpy(tmpBuffer, serialCmd+25, (serialCmdLen-25));
		tmpBuffer[(serialCmdLen-25)] = '\0'; // terminační nula
		pc.printf("backup_mqtt_password=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PASSWORD);
		pc.printf("backup_mqtt_password save succesfull\n");
		pc.printf("========================\n");

	// mqtt normal broker username, max 63 chars
	} else if (strncmp(serialCmd, "get_normal_mqtt_username=", 24) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
		pc.printf("normal_mqtt_username=%s\n", tmpBuffer);
		pc.printf("========================\n");

	// mqtt normal broker password, max 63 chars
	} else if (strncmp(serialCmd, "get_normal_mqtt_password=", 24) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);
		pc.printf("normal_mqtt_password=%s\n", tmpBuffer);
		pc.printf("========================\n");

	// mqtt backup broker username, max 63 chars
	} else if (strncmp(serialCmd, "get_backup_mqtt_username=", 24) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_USERNAME);
		pc.printf("backup_mqtt_username=%s\n", tmpBuffer);
		pc.printf("========================\n");

	// mqtt backup broker password, max 63 chars
	} else if (strncmp(serialCmd, "get_backup_mqtt_password=", 24) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PASSWORD);
		pc.printf("backup_mqtt_password=%s\n", tmpBuffer);
		pc.printf("========================\n");

	// wifi ssid
	} else if (strncmp(serialCmd, "set_wifi_ssid=", 14) == 0) {

		strncpy(tmpBuffer, serialCmd+14, (serialCmdLen-14));
		tmpBuffer[(serialCmdLen-14)] = '\0'; // terminační nula
		pc.printf("wifi_ssid=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &tmpBuffer, EXTMEM_SIZEOF_WIFI_SSID);
		pc.printf("wifi_ssid save succesfull\n");

		pc.printf("========================\n");

	// wifi ssid
	} else if (strncmp(serialCmd, "get_wifi_ssid", 13) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &tmpBuffer, EXTMEM_SIZEOF_WIFI_SSID);
		pc.printf("wifi_ssid=%s\n", tmpBuffer);

		pc.printf("========================\n");

	// wifi username
	} else if (strncmp(serialCmd, "set_wifi_username=", 18) == 0) {

		strncpy(tmpBuffer, serialCmd+18, (serialCmdLen-18));
		tmpBuffer[(serialCmdLen-18)] = '\0'; // terminační nula
		pc.printf("wifi_username=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_WIFI_USERNAME);
		pc.printf("wifi_username save succesfull\n");

		pc.printf("========================\n");

	// wifi username
	} else if (strncmp(serialCmd, "get_wifi_username", 17) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_WIFI_USERNAME);
		pc.printf("wifi_username=%s\n", tmpBuffer);

		pc.printf("========================\n");

	// wifi password
	} else if (strncmp(serialCmd, "set_wifi_password=", 18) == 0) {

		strncpy(tmpBuffer, serialCmd+18, (serialCmdLen-18));
		tmpBuffer[(serialCmdLen-18)] = '\0'; // terminační nula
		pc.printf("wifi_password=%s\n", tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
		pc.printf("wifi_password save succesfull\n");

		pc.printf("========================\n");

	// wifi password
	} else if (strncmp(serialCmd, "get_wifi_password", 17) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
		pc.printf("wifi_password=%s\n", tmpBuffer);

		pc.printf("========================\n");

	// clear device list counter stored in extmem
	} else if (strncmp(serialCmd, "clear_devlist_counter", 21) == 0) {
		uint32_t cnt = 0;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("devlist_counter cleared\n");
		pc.printf("========================\n");

	// get device list counter stored in extmem
	} else if (strncmp(serialCmd, "get_devlist_counter", 19) == 0) {
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("devlist_counter = %d\n", tmp32);
		pc.printf("========================\n");

	// get device list stored in extmem
	} else if (strncmp(serialCmd, "get_devlist_list", 16) == 0) {
		uint32_t cnt = 0;
		device_item_struct tmp_dev;

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(cnt==0){
			pc.printf("devlist_list: empty\n");
		} else {
			pc.printf("devlist_list:\n");
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				pc.printf("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}
		pc.printf("========================\n");

	// set bootloader report
	} else if (strncmp(serialCmd, "set_bootloader_report=", 22) == 0) {
		strncpy(tmpBuffer, serialCmd+22, (serialCmdLen-22));
		tmpBuffer[(serialCmdLen-22)] = '\0'; // terminační nula
		tmp32 = atoi(tmpBuffer);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
		pc.printf("bootloader_report=%d\n", tmp32);
		pc.printf("========================\n");

	// get bootloader report
	} else if (strncmp(serialCmd, "get_bootloader_report", 21) == 0) {

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
		pc.printf("bootloader_report=%d\n", tmp32);
		pc.printf("========================\n");

	// sets autobackup flag saved in external memory
	} else if (strncmp(serialCmd, "set_mac=", 8) == 0){

		strncpy(tmpBuffer, serialCmd+8, (serialCmdLen-8));
		tmpBuffer[(serialCmdLen-8)] = '\0'; // terminační nula
		pc.printf("mac=%s\n", tmpBuffer);
		pc.printf("not implemented yet\n");
		pc.printf("========================\n");

	// prints autobackup flag saved in external memory
	} else if (strncmp(serialCmd, "get_mac", 7) == 0){
		char mac_addr[64];
		get_mac_address(mac_addr);
		pc.printf("mac=%s\n", mac_addr);
		pc.printf("========================\n");

	// sets autobackup flag saved in external memory
	} else if (strncmp(serialCmd, "set_autobackup=", 15) == 0){
		uint32_t autobackup = 0;
		strncpy(tmpBuffer, serialCmd+15, (serialCmdLen-15));
		tmpBuffer[(serialCmdLen-15)] = '\0'; // terminační nula
		autobackup = atoi(tmpBuffer);
		pc.printf("autobackup=%d\n", (unsigned int)autobackup);
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
		pc.printf("autobackup save succesfull\n");
		pc.printf("========================\n");

	// prints autobackup flag saved in external memory
	} else if (strncmp(serialCmd, "get_autobackup", 14) == 0){
		uint32_t autobackup = 0;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &autobackup, EXTMEM_SIZEOF_AUTOBACKUP);
		pc.printf("autobackup=%d\n", (unsigned int)autobackup);
		pc.printf("========================\n");

	// formats internal memory except of bootloader
	} else if (strncmp(serialCmd, "format_intmem", 13) == 0){
		pc.printf("formatting... It can take few seconds; wait until done:\n");
		pc.printf("Not implemented yet\n");
		pc.printf("done!\n");
		pc.printf("========================\n");

	// formats whole external memory
	} else if (strncmp(serialCmd, "format_extmem", 13) == 0){
		pc.printf("formatting %d sectors", SPIFLASH_SECTORS);

		for(i=0; i<SPIFLASH_SECTORS; i++){
			extmem->erase_sectors(i, 1);
			pc.printf(".");
		}

		pc.printf("\ndone!\n");
		pc.printf("========================\n");

	} else if (strncmp(serialCmd, "set_netsource=", 14) == 0){
		strncpy(tmpBuffer, serialCmd+14, (serialCmdLen-14));
		tmpBuffer[(serialCmdLen-14)] = '\0'; // terminační nula
		tmp32 = atoi(tmpBuffer);
		// todo: zmenit nasledujici radek
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
		pc.printf("netsource=%d\n", tmp32);
		pc.printf("========================\n");

	} else if (strncmp(serialCmd, "get_netsource", 13) == 0){
		// zmenit
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
		pc.printf("netsource = %d\n", tmp32);
		pc.printf("========================\n");

	} else if (strncmp(serialCmd, "wifibridge=", 11) == 0){

		strncpy(tmpBuffer, serialCmd + 11, (serialCmdLen - 11));
		tmpBuffer[(serialCmdLen - 11)] = '\0'; // terminační nula
		tmp32 = atoi(tmpBuffer);

		__disable_irq();
		Serial wifi(WIFI_TX, WIFI_RX);
		DigitalOut pinRst(WIFI_RST);
		DigitalOut pinGP0(WIFI_GPIO0);

		wifi.baud(tmp32);
		pc.printf("wifibridge active, baud=%d\n", tmp32);

		pinGP0 = 1;
		pinRst = 1;

		while(1){
	        if(pc.readable()) {
	            wifi.putc(pc.getc());
	            ledSys =! ledSys;
	        }
	        if(wifi.readable()) {
	            pc.putc(wifi.getc());
	            ledSys =! ledSys;
	        }

		}

	} else if (strncmp(serialCmd, "wifiprogram=", 12) == 0){

		strncpy(tmpBuffer, serialCmd + 12, (serialCmdLen - 12));
		tmpBuffer[(serialCmdLen - 12)] = '\0'; // terminační nula
		tmp32 = atoi(tmpBuffer);

		__disable_irq();
		pc.printf("starting wifiprogram\n");

		Serial wifi(WIFI_TX, WIFI_RX);
		DigitalOut pinRst(WIFI_RST);
		DigitalOut pinGP0(WIFI_GPIO0);

		wifi.baud(tmp32);
		pc.printf("wifiprogram active, baud=%d\n", tmp32);

		pinGP0 = 1;
		pinRst = 1;
		wait_ms(1000);
		pinRst = 0;
		wait_ms(100);
		pinGP0 = 0;
		wait_ms(100);
		pinRst = 1;
		wait_ms(100);
		pinGP0 = 1;



		while(1){
	        if(pc.readable()) {
	            wifi.putc(pc.getc());
	            ledSys =! ledSys;
	        }
	        if(wifi.readable()) {
	            pc.putc(wifi.getc());
	            ledSys =! ledSys;
	        }

		}

	// list of all settings
	} else if (strncmp(serialCmd, "get_list", 8) == 0){
		pc.printf("List of settings:\n");
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
		pc.printf("normal_mqtt_hostname=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);
		pc.printf("normal_mqtt_port=%d\n", tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_HOSTNAME);
		pc.printf("backup_mqtt_hostname=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PORT, &tmp32, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PORT);
		pc.printf("backup_mqtt_port=%d\n", tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_USERNAME);
		pc.printf("normal_mqtt_username=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PASSWORD);
		pc.printf("normal_mqtt_password=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_USERNAME);
		pc.printf("backup_mqtt_username=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_MQTT_BACKUP_BROKER_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_MQTT_BACKUP_BROKER_PASSWORD);
		pc.printf("backup_mqtt_password=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &tmpBuffer, EXTMEM_SIZEOF_WIFI_SSID);
		pc.printf("wifi_ssid=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_WIFI_USERNAME);
		pc.printf("wifi_username=%s\n", tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
		pc.printf("wifi_password=%s\n", tmpBuffer);
		uint32_t cnt = 0;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("devlist_counter = %d\n", cnt);
		device_item_struct tmp_dev;
		if(cnt==0){
			pc.printf("devlist_list: empty\n");
		} else {
			pc.printf("devlist_list:\n");
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				pc.printf("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
		pc.printf("bootloader_report=%d\n", tmp32);
		char mac_addr[64];
		get_mac_address(mac_addr);
		pc.printf("mac=%s\n", mac_addr);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
		pc.printf("autobackup=%d\n", (unsigned int)tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
		pc.printf("netsource=%d\n", (unsigned int)tmp32);
		pc.printf("========================\n");

	// reset
	} else if (strncmp(serialCmd, "restart", 5) == 0){
		pc.printf("restarting...\n");
		pc.printf("========================\n");
		wait_ms(100);
		HAL_NVIC_SystemReset();

	} else {
		strncpy(tmpBuffer, serialCmd, serialCmdLen);
		tmpBuffer[serialCmdLen]=0x00; // terminační nula
		pc.printf("Unsupported command (%s; len=%d)\n", tmpBuffer, serialCmdLen);
		pc.printf("========================\n");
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
