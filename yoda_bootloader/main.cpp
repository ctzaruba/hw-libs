#include "mbed.h"
#include "ByzanceSpi.h"
#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"
#include "build_datetime.h"
#include "support_functions.h"
#include "YODA_bootloader_commands.h"
#include "YODA_bootloader_defaults.h"
#include "YODA_bootloader_version.h"
#include "Watchdog.h"
#include "struct_binary.h"
#include "struct_config_yoda.h"

#include "YODA_binary_routines.h"
#include "ByzanceLogger.h"

#define BOOTLOADER_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
#define BOOTLOADER_INFO(...);		ByzanceLogger::info(__VA_ARGS__);

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	2000
#define BOOTLOADER_MODE_WIFIAP_DELAY_MS		5000
#define BOOTLOADER_MODE_FACTORY_DELAY_MS	10000

#define BOOTLOADER_WATCHDOG_TIMEOUT			30.0

typedef enum {
	BOOTLOADER_MODE_JUMP		= 0x01,
	BOOTLOADER_MODE_FLASH		= 0x02,
	BOOTLOADER_MODE_RESTORE		= 0x03,
	BOOTLOADER_MODE_COMMANDS	= 0x04,
	BOOTLOADER_MODE_WIFIAP		= 0x05,
	BOOTLOADER_MODE_FACTORY		= 0x06,
	BOOTLOADER_MODE_UNKNOWN		= 0xFF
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
 * CONSTRUCTORS
 */
Serial *pc;

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

DigitalIn usrBtn(USER_BUTTON);

// pointer na objekt externi pameti
ExtMem *extmem;
IntMem *intmem;

BootloaderMode_TypeDef mode;

string serialCmd;
volatile char incommingData = 0;

struct_config_yoda config;

/*
 * serial RX interrupt callback
 */
void received_char() {
	static char c = 0;
	c = pc->getc();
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

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	//ByzanceLogger::set_baud(115200);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

	pc = new Serial(SERIAL_TX, SERIAL_RX);
	pc->baud(115200);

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

	There is nrf905 not used in bootloader -> SPI speed can be set to maximum - 21 MHz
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
		pc->printf("**** Extmem init FAIL *****\n");
		while(1){
			ledRed=!ledRed;
			wait_ms(500);
		}
	}

    /*
    * READ CONFIGURATION
    */
    rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
    if(rc){
      pc->printf("* Yoda config load: \terror #%d\n", rc);
      while(1);
    }

	/*
	 * BOOTLOADER START
	 */
	if(config.bootloader_report){
		BOOTLOADER_INFO("\n");
		BOOTLOADER_INFO("***************************************************************\n");
		BOOTLOADER_INFO("*\n");
		BOOTLOADER_INFO("* ########  ##    ## ########    ###    ##    ##  ######  ########\n");
		BOOTLOADER_INFO("* ##     ##  ##  ##       ##    ## ##   ###   ## ##    ## ##      \n");
		BOOTLOADER_INFO("* ##     ##   ####       ##    ##   ##  ####  ## ##       ##      \n");
		BOOTLOADER_INFO("* ########     ##       ##    ##     ## ## ## ## ##       ######  \n");
		BOOTLOADER_INFO("* ##     ##    ##      ##     ######### ##  #### ##       ##      \n");
		BOOTLOADER_INFO("* ##     ##    ##     ##      ##     ## ##   ### ##    ## ##      \n");
		BOOTLOADER_INFO("* ########     ##    ######## ##     ## ##    ##  ######  ########\n");
		BOOTLOADER_INFO("* \n");
	}

    /*
    * SET DEFAULT VALUES
    * defaults must be before version change check
    * because for the first time there is 0xFF in whole memory
    * and in change check it wants to show string and fails because there is no null byte
    */
    set_defaults(extmem, &config, "* ");

	/*
	 * CHECK IF BOOTLOADER HAS CHANGED
	 */
	bool bootloader_changed = 0;

	// load binary from extmem
	struct_binary tmp_bin;
	extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));

	// version has changed
	if(BOOTLOADER_VERSION_NAME	!= tmp_bin.version_name)	bootloader_changed++;
	if(BOOTLOADER_VERSION_MAJOR	!= tmp_bin.version_major)	bootloader_changed++;
	if(BOOTLOADER_VERSION_MINOR	!= tmp_bin.version_minor)	bootloader_changed++;
	if(BOOTLOADER_VERSION_PATCH	!= tmp_bin.version_patch)	bootloader_changed++;

	if(bootloader_changed){
		pc->printf("* Bootloader has changed (PROBABLY PROGRAMMED VIA ST-LINK)\n");
		pc->printf("* OLD:\n");
		show_binary(&tmp_bin);

		tmp_bin.version_name	= BOOTLOADER_VERSION_NAME;
		tmp_bin.version_major	= BOOTLOADER_VERSION_MAJOR;
		tmp_bin.version_minor	= BOOTLOADER_VERSION_MINOR;
		tmp_bin.version_patch	= BOOTLOADER_VERSION_PATCH;
		tmp_bin.size 			= INTMEM_SIZEOF_BOOTLOADER;
		tmp_bin.crc 			= 0;
		tmp_bin.timestamp 		= 0;
		char buffer[32];
		sprintf(buffer, "%c%d.%d.%d", BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
		strcpy(tmp_bin.build_id, buffer);
		strcpy(tmp_bin.name, "ST-LINK BOOTLOADER");
		tmp_bin.valid = 1;

		pc->printf("* NEW:\n");
		show_binary(&tmp_bin);

		//rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));
		if(rc){
			pc->printf("* Version update ERROR #%d\n", rc);
		} else {
			pc->printf("* Version update OK\n");
		}
	}

	pc->printf("* Welcome to %s %c%d.%d.%d\n", TOSTRING_TARGET(__BUILD_TARGET__), BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
	pc->printf("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	char full_id[32];
	get_full_id(full_id);
	pc->printf("* FULL ID is %s\n", full_id);
	char mac_addr[64];
	get_mac_address(mac_addr);
	pc->printf("* MAC address is %s\n", mac_addr);


	/*
	 * DEFAULT MODE
	 */
	mode = BOOTLOADER_MODE_JUMP;

	/*
	 * AUTO BACKUP
	 */
	if(config.autobackup) {
		if(config.bootloader_report){
			pc->printf("* Autobackup: \tON\n");
		}
	 }else {
		 if(config.bootloader_report){
			 pc->printf("* Autobackup: \tOFF\n");
		 }
	}

	/*
	 * PREVIOUS LAUNCH CHECK
	 */
	if(config.launched){
		if(config.bootloader_report){
			pc->printf("* Prev. launch: \tERROR (%d)\n", config.launched);
		}
		// if autobackup is ON and previous launch failed -> MODE RESTORE
		if(config.autobackup){
			mode=BOOTLOADER_MODE_RESTORE;
		// if autobackup is OFF and previous launch failed -> MODE COMMANDS
		} else {
			mode=BOOTLOADER_MODE_COMMANDS;
		}
	} else {
		if(config.bootloader_report){
			pc->printf("* Prev. launch: \tOK\n");
		}
	}

	/*
	 * CONFIGURED CHECK
	 */
	if(config.configured){
		if(config.bootloader_report){
			pc->printf("* Configured: \tTRUE\n");
		}
	} else {
		if(config.bootloader_report){
			pc->printf("* Configured: \tFALSE\n");
		}
		mode=BOOTLOADER_MODE_COMMANDS;
	}

	/*
	 * FLASH FLAG CHECK
	 */
	if(config.flashflag){
		if(config.bootloader_report){
			pc->printf("* Flash flag: \tPRESENT\n");
		}
		mode = BOOTLOADER_MODE_FLASH;
	} else	{
		if(config.bootloader_report){
			pc->printf("* Flash flag: \tMISSING\n");
		}

	}

    /*
     * If there is main app, on the begin of INTPART_FIRMWARE part there is value 0x20020000
     */
	uint32_t app_data = *(uint32_t *)(INTPART_FIRMWARE);
    if(app_data == 0xFFFFFFFF){
    	pc->printf("* Main APP: \tMISSING\n");
    	mode = BOOTLOADER_MODE_COMMANDS;
    } else {
    	pc->printf("* Main APP: \tPRESENT\n");
    }

    /*
     * Firmware is trusted?
     */
	if(config.bootloader_report){
		switch(config.trusted){
		case TRUSTED_NONE:
			pc->printf("* Trusted: \t\tNONE\n");
			break;
		case TRUSTED_CONNECTED:
			pc->printf("* Trusted: \t\tCONNECTED\n");
			break;
		case TRUSTED_VERIFIED:
			pc->printf("* Trusted: \t\tVERIFIED\n");
			break;
		default:
			pc->printf("* Trusted: \t\tERROR\n");
		}
	}

	/*
	 * Measure how long is the user button pressed
	 */
	uint32_t presstime = 0;
	uint32_t start = HAL_GetTick();

	while(usrBtn){
		presstime = HAL_GetTick()-start;

		// FACTORY RESET MODE
		if(presstime>BOOTLOADER_MODE_FACTORY_DELAY_MS){
			ledRed = !ledRed;
			wait_ms(10);
			mode = BOOTLOADER_MODE_FACTORY;
			break;

		// WIFI AP MODE
		} else if(presstime>BOOTLOADER_MODE_WIFIAP_DELAY_MS){
			ledRed = 1;
			wait_ms(10);
			ledRed = 0;
			wait_ms(10);
			mode = BOOTLOADER_MODE_WIFIAP;

		// COMMANDS MODE
		} else if (presstime>BOOTLOADER_MODE_COMMANDS_DELAY_MS){
			ledRed = 0;
			mode = BOOTLOADER_MODE_COMMANDS;

		}
	}

	ledRed = 1;

	if(config.bootloader_report){
		switch(mode){
		case BOOTLOADER_MODE_JUMP:
			pc->printf("* Mode: \t\tJUMP\n");
			break;
		case BOOTLOADER_MODE_FLASH:
			pc->printf("* Mode: \t\tFLASH\n");
			break;
		case BOOTLOADER_MODE_RESTORE:
			pc->printf("* Mode: \t\tRESTORE\n");
			break;
		case BOOTLOADER_MODE_COMMANDS:
			pc->printf("* Mode: \t\tCOMMANDS\n");
			break;
		case BOOTLOADER_MODE_WIFIAP:
			pc->printf("* Mode: \t\tWIFI_AP\n");
			break;
		case BOOTLOADER_MODE_FACTORY:
			pc->printf("* Mode: \t\tFACTORY\n");
			break;
		default:
			pc->printf("* Mode: \t\tNOT SET\n");
			mode=BOOTLOADER_MODE_JUMP;
		}
	}

	/*
	 * FLASH/BACKUP/RESTORE PROCESS
	 */
	if(mode==BOOTLOADER_MODE_FLASH){

		// flash process
		flash_firmware(MODE_FLASH, extmem, intmem, ledGrn);

		// clear flashflag
		config.flashflag	= 0;
	    config.launched		= 1;
	    config.trusted		= 0;
		//rc = extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
	    rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
		if(rc){
			 pc->printf("* Yoda config save: \terror #%d\n", rc);
			 while(1);
		} else {
			if(config.bootloader_report){
				pc->printf("* Flash flag:\tERASED\n");
				pc->printf("* Flashing \tDONE\n");
				pc->printf("* Flag 'launched' set\n");
			}
		}

	} else if (mode==BOOTLOADER_MODE_RESTORE){
		// restore process
		rc = flash_firmware(MODE_RESTORE, extmem, intmem, ledGrn);

		if(config.bootloader_report){
			pc->printf("* Restore \t");
			if(rc){
				pc->printf("ERROR\n");
			} else {
				pc->printf("DONE\n");
			}
		}

	} else if (mode==BOOTLOADER_MODE_COMMANDS){

		command_mode();

	} else if (mode==BOOTLOADER_MODE_WIFIAP){

		string cmd;
		cmd.assign("wifiap");
		process_command(extmem, &config, *pc, ledSys, cmd);
		command_mode();

	} else if (mode==BOOTLOADER_MODE_FACTORY){

		string cmd;
		cmd.assign("format_extmem");
		process_command(extmem, &config, *pc, ledSys, cmd);
		cmd.assign("wifiap");
		process_command(extmem, &config, *pc, ledSys, cmd);
		command_mode();

	}

	bootloader_end();

	// sem by se to nikdy nemělo dostat ;)
	while(1);

}

void bootloader_end(){

	// second MAIN APP check -> user could destroy main app with his commands in command mode
	uint32_t app_data = *(uint32_t *)(INTPART_FIRMWARE);
    if(app_data == 0xFFFFFFFF){
    	pc->printf("* Main APP: \tERROR\n");
    	command_mode();
    }

	/*
	 * Watchdog enable
	 */
    if(config.wd_enabled){
    	Watchdog wd;
    	wd.configure(BOOTLOADER_WATCHDOG_TIMEOUT);
    	pc->printf("* Watchdog enabled and configured to %d seconds\n", (int)BOOTLOADER_WATCHDOG_TIMEOUT);
    }

	if(config.bootloader_report){
		pc->printf("* Jump to 0x%08X\n", INTPART_FIRMWARE);
		pc->printf("***************************************************************\n");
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

	pc->printf("Now you can type serial commands.\n");
	pc->printf("Type '%s' for help\n", BOOTLOADER_COMMAND_HELP);

	// serial received char interrupt attach
    pc->attach(&received_char, Serial::RxIrq);

	while(1){

		if(incommingData){

			//set_of_commands();
			process_command(extmem, &config, *pc, ledSys, serialCmd);

			incommingData = 0;
			serialCmd.clear();
		}
	}
}

void jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (INTPART_FIRMWARE + 4);
    JumpToApplication = (pFunction) JumpAddress;

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) INTPART_FIRMWARE);

    JumpToApplication();
}
