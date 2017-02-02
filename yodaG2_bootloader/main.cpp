#include "mbed.h"

#include "ByzanceSpi.h"
#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"

#include "build_datetime.h"
#include "support_functions.h"
#include "devlist_structs.h"
#include "memsize.h"
#include "yodaG2_bootloader_commands.h"

/*
 * COMMAND PERMISSIONS
 */
#define PERMISSION_READ		"r"
#define PERMISSION_WRITE	"w"
#define PERMISSION_RW		"rw"

/****************************************************************
 ****************************************************************
 **********			 BOOTLOADER COMMANDS
 ****************************************************************
 ****************************************************************/

/**********************************************
 *
 * Read commands (without parameter)
 *
 **********************************************/

// show help
#define BOOTLOADER_COMMAND_HELP							(const char*)"help"

// overview of parameters
#define BOOTLOADER_COMMAND_OVERVIEW						(const char*)"overview"

// restart MCU
#define BOOTLOADER_COMMAND_RESTART						(const char*)"restart"

// version of bootloader
#define BOOTLOADER_COMMAND_VERSION						(const char*)"version"

// type of target
#define BOOTLOADER_COMMAND_TARGET						(const char*)"target"

// yoda fullid
#define BOOTLOADER_COMMAND_FULLID						(const char*)"fullid"

// hash
#define BOOTLOADER_COMMAND_HASH							(const char*)"hash"

// velikost pameti
#define BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER			(const char*)"memsize_bootloader"
#define BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE				(const char*)"memsize_firmware"
#define BOOTLOADER_COMMAND_MEMSIZE_BUFFER				(const char*)"memsize_buffer"

// format memory
#define BOOTLOADER_COMMAND_FORMAT_INTMEM				(const char*)"format_intmem"
#define BOOTLOADER_COMMAND_FORMAT_EXTMEM				(const char*)"format_extmem"

// devlist
#define BOOTLOADER_COMMAND_DEVLIST_CLEAR				(const char*)"devlist_clear"
#define BOOTLOADER_COMMAND_DEVLIST_COUNTER				(const char*)"devlist_counter"
#define BOOTLOADER_COMMAND_DEVLIST_LIST					(const char*)"devlist_list"

/**********************************************
 *
 * Read and write commands (with and without parameter)
 *
 **********************************************/

/*
 * NORMAL connection
 * manage normal MQTT connection
 */
#define BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME			(const char*)"normal_mqtt_hostname"
#define BOOTLOADER_COMMAND_NORMAL_MQTT_PORT				(const char*)"normal_mqtt_port"
#define BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME			(const char*)"normal_mqtt_username"
#define BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD			(const char*)"normal_mqtt_password"

/*
 * BACKUP connection
 * manage backup MQTT connection
 */
#define BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME			(const char*)"backup_mqtt_hostname"
#define BOOTLOADER_COMMAND_BACKUP_MQTT_PORT				(const char*)"backup_mqtt_port"
#define BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME			(const char*)"backup_mqtt_username"
#define BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD			(const char*)"backup_mqtt_password"

/*
 * WIFI
 * manage wireless connection
 */
#define BOOTLOADER_COMMAND_WIFI_SSID					(const char*)"wifi_ssid"
#define BOOTLOADER_COMMAND_WIFI_PASSWORD				(const char*)"wifi_password"

/*
 * Alias
 * used for better device recognition in human readable format (ASCII)
 */
#define BOOTLOADER_COMMAND_ALIAS						(const char*)"alias"

/*
 * MAC address
 * manage MAC address
 */
#define BOOTLOADER_COMMAND_MAC							(const char*)"mac"

/*
 * BOOTLOADER REPORT
 * enable or disable text bootloader report
 */
#define BOOTLOADER_COMMAND_BOOTLOADER_REPORT			(const char*)"bootloader_report"

/*
 * AUTOBACKUP
 * enable or disable firmware autobackup feature
 */
#define BOOTLOADER_COMMAND_AUTOBACKUP					(const char*)"autobackup"

/*
 * NETSOURCE
 * enable or disable netsource (preferred internet interface)
 */
#define BOOTLOADER_COMMAND_NETSOURCE					(const char*)"netsource"

/*
 * CONFIGURED
 * manage if bootloader is configured
 */
#define BOOTLOADER_COMMAND_CONFIGURED					(const char*)"configured"

/*
 * TIMESTAMP
 * manage RTC settings
 */
#define BOOTLOADER_COMMAND_TIMESTAMP					(const char*)"timestamp"

/**********************************************
 *
 * Write commands only (parameter only)
 *
 **********************************************/

/*
 * WIFIBRIDGE
 * enable ESP8266 bridge mode
 */
#define BOOTLOADER_COMMAND_WIFIBRIDGE					(const char*)"wifibridge"

/*
 * WIFIPROGRAM
 * enable ESP8266 programming mode
 */
#define BOOTLOADER_COMMAND_WIFIPROGRAM					(const char*)"wifiprogram"

/****************************************************************
 *
 * END OF COMMANDS
 *
 ****************************************************************/

#define BOOTLOADER_VERSION_MAJOR	(uint8_t)1
#define BOOTLOADER_VERSION_MINOR	(uint8_t)0
#define BOOTLOADER_VERSION_SUBMINOR	(uint8_t)0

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

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void jump(void);
void bootloader_end();
void set_of_commands();
void commands();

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

BootloaderMode_TypeDef mode;

string serialCmd;
//int	serialCmdLen = 0;
char tmpBuffer[256];
volatile char incommingData = 0;

//int  cCnt = 0;

/*
 * serial RX interrupt callback
 */
void received_char() {

	static char c = 0;

	c = pc.getc();

	if(c=='\n'){
		//serialCmdLen = cCnt;
		//cCnt = 0;
		incommingData = 1;
	} else if(c=='\r') {
		// ignoruje \r
	} else {
		serialCmd += c;
		//cCnt++;
	}
}


int main() {

	ledRed = 1;
	ledSys = 0;
	ledGrn = 0;

	pc.baud(921600);

	char rc = 0;

	ByzanceSpi * _spi = new ByzanceSpi(Y17,  Y14, Y16);

	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;
	spi_settings.speed	 		= 5250000;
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

	//rc = extmem->init(&spi_settings);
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
	 * Zjistí se, jestli device nakonfigurovaný, nebo ne
	 */
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &configured, EXTMEM_SIZEOF_CONFIGURED);

	/*
	 * pokud nebyla externí flash nikdy nastavená, má hodnotu 0xFFFFFFFF
	 * v takovém případě chceme skočit do command režimu
	 * v opačném případě bootloader pokračuje standardně
	 */
	if(configured == 0xFFFFFFFF){
		configured = 0;
	} else if(configured > 1){
		configured = 1;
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

	if(!configured) commands();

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

	        commands();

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

	/*
	 * HELP
	 */
	if (serialCmd.compare(BOOTLOADER_COMMAND_HELP) == 0){

		// without parameters
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_HELP, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_OVERVIEW, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_RESTART, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_VERSION, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TARGET, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FULLID, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_HASH, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_INTMEM, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_FORMAT_EXTMEM, PERMISSION_READ);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_CLEAR, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, PERMISSION_READ);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_DEVLIST_LIST, PERMISSION_READ);

		// with and without parameters
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD, PERMISSION_RW);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD, PERMISSION_RW);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFI_SSID, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, PERMISSION_RW);

		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_ALIAS, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_MAC, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_AUTOBACKUP, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_NETSOURCE, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_CONFIGURED, PERMISSION_RW);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_TIMESTAMP, PERMISSION_RW);

		// with parameter only
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIBRIDGE, PERMISSION_WRITE);
		pc.printf("%s (%s)\n", BOOTLOADER_COMMAND_WIFIPROGRAM, PERMISSION_WRITE);

	/*
	 * OVERVIEW OF SETTINGS
	 */
	} else if(serialCmd.compare(BOOTLOADER_COMMAND_OVERVIEW) == 0){

		// version
		pc.printf("%s=%d.%d.%d\n", BOOTLOADER_COMMAND_VERSION, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);

		// target
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_TARGET, "BYZANCE_YODAG2");

		// fullid
		char full_id[32];
		get_full_id(full_id);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);

		// hash
		uint32_t hash = 0;
		hash = get_chip_hash();
		pc.printf("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, hash);

		// memsize
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

		// normal connection
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME, tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT, tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME, tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD, tmpBuffer);

		// backup connection
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME, tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT, tmp32);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME, tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD, tmpBuffer);

		// wifi
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &tmpBuffer, EXTMEM_SIZEOF_WIFI_SSID);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_WIFI_SSID, tmpBuffer);
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_WIFI_PASSWORD, tmpBuffer);

		// devlist
		uint32_t cnt = 0;
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, cnt);
		device_item_struct tmp_dev;
		if(cnt==0){
			pc.printf("%s=empty\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
		} else {
			pc.printf("%s:\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				pc.printf("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}

		// alias
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, &tmpBuffer, EXTMEM_SIZEOF_ALIAS);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_ALIAS, tmpBuffer);

		// mac address
		char mac_addr[64];
		get_mac_address(mac_addr);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_MAC, mac_addr);

		// bootloader report
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_BOOTLOADER_REPORT, tmp32);

		// autobackup
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_AUTOBACKUP, (unsigned int)tmp32);

		// netsource
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_NETSOURCE, (unsigned int)tmp32);

		// configured
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_CONFIGURED, (unsigned int)tmp32);

		// timestamp
		time_t timestamp = 0;
		time(&timestamp);
		pc.printf("%s=%u\n", BOOTLOADER_COMMAND_TIMESTAMP, (unsigned int)timestamp);

	/*
	 * RESTART
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_RESTART)) == 0){

		pc.printf("%s\n", BOOTLOADER_COMMAND_RESTART);
		wait_ms(100);
		HAL_NVIC_SystemReset();

	/*
	 * VERSION
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_VERSION)) == 0){

		pc.printf("%s=%d.%d.%d\n", BOOTLOADER_COMMAND_VERSION, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);

	/*
	 * TARGET
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_TARGET)) == 0){

		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_TARGET, "BYZANCE_YODAG2");

	/*
	 * FULLID
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_FULLID)) == 0){

		// fullid
		char full_id[32];
		get_full_id(full_id);
		pc.printf("%s=%s\n", BOOTLOADER_COMMAND_FULLID, full_id);

	/*
	 * HASH
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_HASH)) == 0){

		uint32_t hash = 0;
		hash = get_chip_hash();
		pc.printf("%s=0x%08X\n", BOOTLOADER_COMMAND_HASH, hash);

	/*
	 * MEMSIZE BOOTLOADER
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER)) == 0){
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BOOTLOADER, MEMSIZE_BOOTLOADER);
	/*
	 * MEMSIZE FIRMWARE
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE)) == 0){
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_FIRMWARE, MEMSIZE_FIRMWARE);

	/*
	 * MEMSIZE BUFFER
	 */
	} else if ((serialCmd.compare(BOOTLOADER_COMMAND_MEMSIZE_BUFFER)) == 0){
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_MEMSIZE_BUFFER, MEMSIZE_BUFFER);

	/*
	 * FORMAT INTMEM
	 */
	} else if(serialCmd.compare(BOOTLOADER_COMMAND_FORMAT_INTMEM) == 0){

		pc.printf("It can take few seconds; wait until done. Formatting...\n");
		pc.printf("Not implemented yet\n");
		pc.printf("done!\n");
		pc.printf("========================\n");

	/*
	 * FORMAT EXTMEM
	 */
	} else if(serialCmd.compare(BOOTLOADER_COMMAND_FORMAT_EXTMEM) == 0){

		pc.printf("formatting %d sectors", SPIFLASH_SECTORS);

		for(i=0; i<SPIFLASH_SECTORS; i++){
			extmem->erase_sectors(i, 1);
			pc.printf(".");
		}

		pc.printf("\ndone!\n");

	/*
	 * DEVLIST CLEAR
	 */
	} else if (serialCmd.compare(BOOTLOADER_COMMAND_DEVLIST_CLEAR) == 0){
		uint32_t cnt = 0;
		extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("%s\n", BOOTLOADER_COMMAND_DEVLIST_CLEAR);

	/*
	 * DEVLIST COUNTER
	 */
	} else if (serialCmd.compare(BOOTLOADER_COMMAND_DEVLIST_COUNTER) == 0){
		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &tmp32, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		pc.printf("%s=%d\n", BOOTLOADER_COMMAND_DEVLIST_COUNTER, tmp32);

	/*
	 * DEVLIST LIST
	 */
	} else if (serialCmd.compare(BOOTLOADER_COMMAND_DEVLIST_LIST) == 0){
		uint32_t cnt = 0;
		device_item_struct tmp_dev;

		extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &cnt, EXTMEM_SIZEOF_DEVLIST_COUNTER);
		if(cnt==0){
			pc.printf("%s=empty\n", BOOTLOADER_COMMAND_DEVLIST_LIST);
		} else {
			pc.printf("devlist_list:\n");
			// vypise ulozene zarizeni z extmem
			for(uint32_t i = 0; i<cnt; i++){
				extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				pc.printf("(%03d) %s, itf=%d, saved=%d, state=%d, timeout_cnt = %d\n", i, tmp_dev.full_id, tmp_dev.itf, tmp_dev.saved, tmp_dev.state, tmp_dev.timeout_cnt);
			}
		}

	/*
	 * NORMAL broker HOSTNAME
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_HOSTNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_NORMAL_MQTT_HOSTNAME);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PORT
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT), BOOTLOADER_COMMAND_NORMAL_MQTT_PORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PORT);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PORT)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_NORMAL_MQTT_PORT);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker USERNAME
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME), BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_USERNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_NORMAL_MQTT_USERNAME);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NORMAL broker PASSWORD
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD), BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_NORMAL_MQTT_PASSWORD)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NORMAL_MQTT_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_NORMAL_MQTT_PASSWORD);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker HOSTNAME
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_HOSTNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_HOSTNAME, &tmpBuffer, EXTMEM_SIZEOF_BACKUP_MQTT_HOSTNAME);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PORT
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT), BOOTLOADER_COMMAND_BACKUP_MQTT_PORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PORT);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PORT)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PORT, &tmp32, EXTMEM_SIZEOF_BACKUP_MQTT_PORT);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker USERNAME
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME), BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_USERNAME)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_USERNAME, &tmpBuffer, EXTMEM_SIZEOF_BACKUP_MQTT_USERNAME);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BACKUP broker PASSWORD
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD), BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_BACKUP_MQTT_PASSWORD)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BACKUP_MQTT_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_BACKUP_MQTT_PASSWORD);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFI SSID
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_SSID), BOOTLOADER_COMMAND_WIFI_SSID) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFI_SSID);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_WIFI_SSID)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_SSID)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, (char*)arg.c_str(), EXTMEM_SIZEOF_WIFI_SSID);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_SSID)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_SSID, &tmpBuffer, EXTMEM_SIZEOF_WIFI_SSID);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFI PASSWORD
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD), BOOTLOADER_COMMAND_WIFI_PASSWORD) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFI_PASSWORD);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, (char*)arg.c_str(), EXTMEM_SIZEOF_WIFI_PASSWORD);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_WIFI_PASSWORD)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_WIFI_PASSWORD, &tmpBuffer, EXTMEM_SIZEOF_WIFI_PASSWORD);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * ALIAS
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_ALIAS), BOOTLOADER_COMMAND_ALIAS) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_ALIAS);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_ALIAS)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_ALIAS)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_ALIAS)+1);
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, (char*)arg.c_str(), EXTMEM_SIZEOF_ALIAS);
				pc.printf("%s\n", arg.c_str());

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_ALIAS)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_ALIAS, &tmpBuffer, EXTMEM_SIZEOF_ALIAS);
			pc.printf("%s\n", tmpBuffer);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * MAC ADDRESS
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_MAC), BOOTLOADER_COMMAND_MAC) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_MAC);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_MAC)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_MAC)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_MAC)+1);
				/*
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
				pc.printf("%d\n", tmp32);
				*/

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_MAC)){

			char mac_addr[32];
			get_mac_address(mac_addr);
			pc.printf("%s\n", mac_addr);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * BOOTLOADER REPORT
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT), BOOTLOADER_COMMAND_BOOTLOADER_REPORT) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_BOOTLOADER_REPORT);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_BOOTLOADER_REPORT)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_BOOTLOADER_REPORT, &tmp32, EXTMEM_SIZEOF_BOOTLOADER_REPORT);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * AUTOBACKUP
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_AUTOBACKUP), BOOTLOADER_COMMAND_AUTOBACKUP) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_AUTOBACKUP);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_AUTOBACKUP)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_AUTOBACKUP)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_AUTOBACKUP, &tmp32, EXTMEM_SIZEOF_AUTOBACKUP);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * NETSOURCE
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_NETSOURCE), BOOTLOADER_COMMAND_NETSOURCE) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_NETSOURCE);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_NETSOURCE)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_NETSOURCE)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_NETSOURCE)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_NETSOURCE)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_NETSOURCE, &tmp32, EXTMEM_SIZEOF_NETSOURCE);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * CONFIGURED
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_CONFIGURED), BOOTLOADER_COMMAND_CONFIGURED) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_CONFIGURED);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_CONFIGURED)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_CONFIGURED)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_CONFIGURED)+1);
				tmp32 = atoi(arg.c_str());
				extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
				pc.printf("%d\n", tmp32);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_CONFIGURED)){

			extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_CONFIGURED, &tmp32, EXTMEM_SIZEOF_CONFIGURED);
			pc.printf("%d\n", tmp32);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * TIMESTAMP
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_TIMESTAMP), BOOTLOADER_COMMAND_TIMESTAMP) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_TIMESTAMP);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_TIMESTAMP)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_TIMESTAMP)) == '='){

				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_TIMESTAMP)+1);
				time_t timestamp = 0;
				timestamp = atoi(arg.c_str());
				set_time(timestamp);

				// nastavit timestamp
				pc.printf("%u\n", (unsigned int)timestamp);

			} else {
				pc.printf("error\n");
			}

		// presna delka pro get
		} else if(serialCmd.size()==strlen(BOOTLOADER_COMMAND_TIMESTAMP)){

			// precist timestamp
			time_t timestamp = 0;
			time(&timestamp);
			pc.printf("%u\n", (unsigned int)timestamp);

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFIBRIDGE
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIBRIDGE), BOOTLOADER_COMMAND_WIFIBRIDGE) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFIBRIDGE);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_WIFIBRIDGE)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_WIFIBRIDGE)) == '='){

				// prepocte argument na cislo
				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_WIFIBRIDGE)+1);
				tmp32 = atoi(arg.c_str());

				// tu se zapne wifibridge
				__disable_irq();
				Serial wifi(WIFI_TX, WIFI_RX);
				DigitalOut pinRst(WIFI_RST);
				DigitalOut pinGP0(WIFI_GPIO0);

				wifi.baud(tmp32);

				pinGP0 = 1;
				pinRst = 1;

				pc.printf("%d\n", tmp32);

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

			} else {
				pc.printf("error\n");
			}

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * WIFIPROGRAM
	 */
	} else if(serialCmd.compare(0, strlen(BOOTLOADER_COMMAND_WIFIPROGRAM), BOOTLOADER_COMMAND_WIFIPROGRAM) == 0){

		pc.printf("%s=", BOOTLOADER_COMMAND_WIFIPROGRAM);

		// dostatecna delka pro set
		if(serialCmd.size()>strlen(BOOTLOADER_COMMAND_WIFIPROGRAM)+1){

			// obsahuje rovnitko
			if(serialCmd.at(strlen(BOOTLOADER_COMMAND_WIFIPROGRAM)) == '='){

				// prepocte argument na cislo
				string arg = serialCmd.substr(strlen(BOOTLOADER_COMMAND_WIFIPROGRAM)+1);
				tmp32 = atoi(arg.c_str());

				// tu se zapne wifiprogram
				__disable_irq();

				Serial wifi(WIFI_TX, WIFI_RX);
				DigitalOut pinRst(WIFI_RST);
				DigitalOut pinGP0(WIFI_GPIO0);

				wifi.baud(tmp32);
				pc.printf("%d\n", tmp32);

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

			} else {
				pc.printf("error\n");
			}

		// pravdepodobne zapomenuty argument za rovnitkem
		} else {
			pc.printf("error\n");
		}

	/*
	 * UNSUPPORTED COMMAND
	 */
	} else {

		pc.printf("%s=error\n", serialCmd.c_str());
	}

}

void commands(){
	// zase zapnu ledku
	ledRed = 1;

	pc.printf("* Mode: COMMANDS\n");

	pc.printf("Now you can type serial commands.\n");
	pc.printf("Type '%s' for help\n", BOOTLOADER_COMMAND_HELP);

	// serial received char interrupt attach
    pc.attach(&received_char);

	while(1){

		if(incommingData){

			set_of_commands();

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
