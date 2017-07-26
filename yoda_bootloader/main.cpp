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

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#define BOOTLOADER_LED_ON 	1
	#define BOOTLOADER_LED_OFF 	0
#elif defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	// LED module with common cathode -> inverted
	#define BOOTLOADER_LED_ON 	0
	#define BOOTLOADER_LED_OFF 	1
#endif

#include "USBSerial.h"
USBSerial usb(0x1f01, 0x2013, 0x0002, false);

Serial *pc;

typedef enum : unsigned char {
	BOOTLOADER_SOURCE_SERIAL,
	BOOTLOADER_SOURCE_USB
} BootloaderSource_t;

#define BOOTLOADER_INFO(...);		bootloader_print(__VA_ARGS__);

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	2000
#define BOOTLOADER_MODE_WIFIAP_DELAY_MS		5000
#define BOOTLOADER_MODE_FACTORY_DELAY_MS	10000

#define USB_CONFIGURE_TIMEOUT	500 //ms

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
void bootloader_app();
void bootloader_end();
void command_mode();
void bootloader_print(const char* format, ...);


#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	// NO RGB module
	DigitalOut ledSys(LED_SYS);
	DigitalOut ledRed(LED_RED);
	DigitalOut ledGrn(LED_GRN);
#elif defined (TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	// RGB module
	// note: LEDS are inverted because of common cathode
	DigitalOut ledRed(LED_RED);
	DigitalOut ledGrn(LED_GREEN);
	DigitalOut ledBlu(LED_BLUE);
#endif

DigitalIn usrBtn(USER_BUTTON);

// pointer na objekt externi pameti
ExtMem *extmem;
IntMem *intmem;

BootloaderMode_TypeDef mode;

string serialCmd;

volatile char				data_flag = 0;
//volatile BootloaderSource_t	data_source;

struct_config_yoda config;

/*
 * serial RX interrupt callback
 */
void received_char() {
	static char c = 0;
	c = pc->getc();
	if(c=='\n'){
		//data_source = BOOTLOADER_SOURCE_SERIAL;
		ByzanceLogger::init(pc);
		data_flag = 1;
	} else if(c=='\r') {
		// ignoruje \r
	} else {
		serialCmd += c;
	}
}

void received_msg(){
	static char c = 0;
	while(usb.available()){
		c = usb.getc();
		if(c=='\n'){
			//data_source = BOOTLOADER_SOURCE_USB;
			ByzanceLogger::init(&usb);
			data_flag = 1;
		} else if(c=='\r') {
			// ignoruje \r
		} else {
			serialCmd += c;
		}
	}
}

bool welcome = false;

void settings(int baud, int bits, int parity, int stop){

	// wait to reconfigure with new settings or timeout
	Timer t;
	t.start();

	while(!usb.configured()){
		wait_ms(100);
		if(t.read_ms()>USB_CONFIGURE_TIMEOUT){
			//data_source = BOOTLOADER_SOURCE_SERIAL;
			break;
		}
	}

	//data_source = BOOTLOADER_SOURCE_USB;

	welcome = true;

}

int main() {

#if defined(TARGET_BYZANCE_YODAG2)
	ledRed = BOOTLOADER_LED_ON;
	ledSys = BOOTLOADER_LED_OFF;
	ledGrn = BOOTLOADER_LED_OFF;
#elif defined(TARGET_BYZANCE_YODAG3E)
	// control is inverted
	ledRed	= BOOTLOADER_LED_ON;
	ledGrn	= BOOTLOADER_LED_OFF;
	ledBlu	= BOOTLOADER_LED_OFF;
#endif


	Timer t;
	t.start();

	// wait for USB to configure
	while(!usb.configured()){
		wait_ms(100);
		if(t.read_ms()>USB_CONFIGURE_TIMEOUT) break;
	}

	usb.attach(&settings);


	pc = new Serial(SERIAL_TX, SERIAL_RX);
	pc->baud(115200);
	ByzanceLogger::init(&usb);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	char rc = 0;

	ByzanceSpi * _spi = new ByzanceSpi(MEM_MOSI, MEM_MISO, MEM_CLK);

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

	There is nrf905 not used in bootloader YODAG2 -> SPI speed can be set to maximum - 21 MHz
	For YODAG3E its limited to 42MHz
	*/
	#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
		spi_settings.speed	 		= 21000000;
		spi_settings.manID	 		= 0x20;
		spi_settings.memType		= 0xBA;
	#elif defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
		spi_settings.speed	 		= 42000000;
		spi_settings.manID	 		= 0x01;
		spi_settings.memType		= 0x40;
	#else
		#error "Unknown target"
	#endif
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	spi_settings.spi_csn		= MEM_CS;

	do {
		rc = extmem->init(&spi_settings, _spi);
		if(rc){
			BOOTLOADER_INFO("**** Extmem init FAIL *****\n");
			ledRed=!ledRed;
			wait_ms(500);
		}
	} while(rc);

	//wait_ms(100);

	do {
		rc = extmem->check_ok();
		if(rc){
			BOOTLOADER_INFO("**** Extmem check FAIL *****\n");
			ledRed=!ledRed;
			wait_ms(500);
		}
	} while(rc);

	intmem->init();

    /*
    * READ CONFIGURATION
    */
    rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
    if(rc){
    	BOOTLOADER_INFO("* Yoda config load: \terror #%d\n", rc);
    	while(1);
    }

    bootloader_app();

}

void bootloader_app(){

	int rc = 0;

	/*
	 * BOOTLOADER START
	 */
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
		BOOTLOADER_INFO("* Bootloader has changed (PROBABLY PROGRAMMED VIA ST-LINK)\n");
		BOOTLOADER_INFO("* OLD: %c%d.%d.%d\n", tmp_bin.version_name, tmp_bin.version_major, tmp_bin.version_minor, tmp_bin.version_patch);
		//show_binary(&tmp_bin);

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

		BOOTLOADER_INFO("* NEW: %c%d.%d.%d\n", tmp_bin.version_name, tmp_bin.version_major, tmp_bin.version_minor, tmp_bin.version_patch);

		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &tmp_bin, sizeof(struct_binary));
		if(rc){
			BOOTLOADER_INFO("* Version update ERROR #%d\n", rc);
		} else {
			BOOTLOADER_INFO("* Version update OK\n");
		}
	}

	BOOTLOADER_INFO("* Welcome to %s %c%d.%d.%d\n", TOSTRING_TARGET(__BUILD_TARGET__), BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
	BOOTLOADER_INFO("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	char full_id[32];
	get_fullid(full_id);
	BOOTLOADER_INFO("* FULL ID is %s\n", full_id);
	char mac_addr[64];
	get_mac_address(mac_addr);
	BOOTLOADER_INFO("* MAC address is %s\n", mac_addr);
	BOOTLOADER_INFO("* Alias is %s\n", config.alias);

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
				if(!mode){
					mode = BOOTLOADER_MODE_FACTORY;
				}
				break;

			// WIFI AP MODE
			} else if(presstime>BOOTLOADER_MODE_WIFIAP_DELAY_MS){
				ledRed = 1;
				wait_ms(10);
				ledRed = 0;
				wait_ms(10);
				if(!mode){
					mode = BOOTLOADER_MODE_WIFIAP;
				}

			// COMMANDS MODE
			} else if (presstime>BOOTLOADER_MODE_COMMANDS_DELAY_MS){

				ledRed = BOOTLOADER_LED_OFF;

				#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
					ledBlu = BOOTLOADER_LED_ON;
				#endif

				if(!mode){
					mode = BOOTLOADER_MODE_COMMANDS;
				}

			}
		}

		#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
			ledRed = BOOTLOADER_LED_ON;
		#endif

	/*
	 * AUTO BACKUP
	 */
	if(config.autobackup) {
		BOOTLOADER_INFO("* Autobackup: \tON\n");
	} else {
		BOOTLOADER_INFO("* Autobackup: \tOFF\n");
	}

	/*
	 * RESTARTBL
	 */
	if(config.restartbl) {
		BOOTLOADER_INFO("* Restart BL: \tON\n");
		if(!mode){
			mode=BOOTLOADER_MODE_COMMANDS;
		    rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
			if(rc){
				BOOTLOADER_INFO("* Yoda config save: \terror #%d\n", rc);
				 while(1);
			}
		}
	} else {
		BOOTLOADER_INFO("* Restart BL: \tOFF\n");
	}

	/*
	 * PREVIOUS LAUNCH CHECK
	 */
	if(config.launched){
		BOOTLOADER_INFO("* Prev. launch: \tERROR (%d)\n", config.launched);

		// if binary launch failed, attemp to to run restore in all cases
		// in restore process is checked validity of backup file
		if(!mode){
			mode=BOOTLOADER_MODE_RESTORE;
		}

	} else {
		BOOTLOADER_INFO("* Prev. launch: \tOK\n");
	}

	/*
	 * CONFIGURED CHECK
	 */
	if(config.configured){
		BOOTLOADER_INFO("* Configured: \tTRUE\n");
	} else {
		BOOTLOADER_INFO("* Configured: \tFALSE\n");
		if(!mode){
			mode=BOOTLOADER_MODE_COMMANDS;
		}
	}

	/*
	 * FLASH FLAG CHECK
	 */
	if(config.flashflag){
		BOOTLOADER_INFO("* Flash flag: \tPRESENT\n");
		if(!mode){
			mode = BOOTLOADER_MODE_FLASH;
		}
	} else	{
		BOOTLOADER_INFO("* Flash flag: \tMISSING\n");
	}

    /*
     * If there is main app, on the begin of INTPART_FIRMWARE part there is value 0x20020000
     */
	uint32_t app_data = *(uint32_t *)(INTPART_FIRMWARE);
    if(app_data == 0xFFFFFFFF){
    	BOOTLOADER_INFO("* Main APP: \tMISSING\n");
    	if(!mode){
    		mode = BOOTLOADER_MODE_COMMANDS;
    	}
    } else {
    	BOOTLOADER_INFO("* Main APP: \tPRESENT\n");
    }

    /*
     * Firmware is trusted?
     */
	switch(config.trusted){
	case TRUSTED_NONE:
		BOOTLOADER_INFO("* Trusted: \t\tNONE\n");
		break;
	case TRUSTED_CONNECTED:
		BOOTLOADER_INFO("* Trusted: \t\tCONNECTED\n");
		break;
	case TRUSTED_VERIFIED:
		BOOTLOADER_INFO("* Trusted: \t\tVERIFIED\n");
		break;
	default:
		BOOTLOADER_INFO("* Trusted: \t\tERROR\n");
	}

	/*
	 * DEFAULT MODE
	 */
	if(!mode){
		mode = BOOTLOADER_MODE_JUMP;
	}

	/*
	 * MODE RESOLVING
	 */
	switch(mode){
	case BOOTLOADER_MODE_JUMP:
		BOOTLOADER_INFO("* Mode: \t\tJUMP\n");
		break;
	case BOOTLOADER_MODE_FLASH:
		BOOTLOADER_INFO("* Mode: \t\tFLASH\n");
		break;
	case BOOTLOADER_MODE_RESTORE:
		BOOTLOADER_INFO("* Mode: \t\tRESTORE\n");
		break;
	case BOOTLOADER_MODE_COMMANDS:
		BOOTLOADER_INFO("* Mode: \t\tCOMMANDS\n");
		break;
	case BOOTLOADER_MODE_WIFIAP:
		BOOTLOADER_INFO("* Mode: \t\tWIFI_AP\n");
		break;
	case BOOTLOADER_MODE_FACTORY:
		BOOTLOADER_INFO("* Mode: \t\tFACTORY\n");
		break;
	default:
		BOOTLOADER_INFO("* Mode: \t\tERROR\n");
		if(!mode){
			mode=BOOTLOADER_MODE_COMMANDS;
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

	    rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_yoda));
		if(rc){
			BOOTLOADER_INFO("* Yoda config save: \terror #%d\n", rc);
			 while(1);
		} else {
			BOOTLOADER_INFO("* Flash flag:\tERASED\n");
			BOOTLOADER_INFO("* Flashing \tDONE\n");
			BOOTLOADER_INFO("* Flag 'launched' set\n");
		}

	} else if (mode==BOOTLOADER_MODE_RESTORE){
		// restore process
		rc = flash_firmware(MODE_RESTORE, extmem, intmem, ledGrn);

		BOOTLOADER_INFO("* Restore \t");
		if(rc){
			BOOTLOADER_INFO("ERROR\n");
		} else {
			BOOTLOADER_INFO("DONE\n");
		}

	} else if (mode==BOOTLOADER_MODE_COMMANDS){

		command_mode();

	} else if (mode==BOOTLOADER_MODE_WIFIAP){

		string cmd;
		cmd.assign("wifiap");
		#if defined(TARGET_BYZANCE_YODAG2)
			process_command(extmem, intmem, &config, ledSys, cmd);
		#elif defined(TARGET_BYZANCE_YODAG3E)
			process_command(extmem, intmem, &config, ledRed, cmd);
		#endif
		command_mode();

	} else if (mode==BOOTLOADER_MODE_FACTORY){

		string cmd;
		cmd.assign("format_extmem");
		#if defined(TARGET_BYZANCE_YODAG2)
			process_command(extmem, intmem, &config, ledSys, cmd);
		#elif defined(TARGET_BYZANCE_YODAG3E)
			process_command(extmem, intmem, &config, ledRed, cmd);
		#endif
		cmd.assign("wifiap");

		#if defined(TARGET_BYZANCE_YODAG2)
			process_command(extmem, intmem, &config, ledSys, cmd);
		#elif defined(TARGET_BYZANCE_YODAG3E)
			process_command(extmem, intmem, &config, ledRed, cmd);
		#endif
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
    	BOOTLOADER_INFO("* Main APP: \tERROR\n");
    	command_mode();
    }

	/*
	 * Watchdog enable
	 */
    // must check for wd_times bigger than 0,
    // otherwise bootloader will fail because of diving by 0 while configuring wd
    if((config.wd_enabled)&&(config.wd_time)){

    	Watchdog wd;
    	wd.configure((float)config.wd_time);
    	BOOTLOADER_INFO("* Watchdog enabled and configured to %d seconds\n", (int)config.wd_time);
    } else {
    	BOOTLOADER_INFO("* Watchdog disabled\n");
    }

    BOOTLOADER_INFO("* Jump to 0x%08X\n", INTPART_FIRMWARE);
	BOOTLOADER_INFO("***************************************************************\n");

	ledRed = BOOTLOADER_LED_OFF;
	ledGrn = BOOTLOADER_LED_OFF;

#if defined(TARGET_BYZANCE_YODAG2)
	ledSys = BOOTLOADER_LED_OFF;
#else
	ledBlu = BOOTLOADER_LED_ON;
#endif

	// wait until printf is printed
	wait_ms(1);

	usb.unconfigureDevice();

	usb.disconnect();

	// wait to uncofingure
	while(usb.configured()){
		wait_ms(10);
		//ledRed = !ledRed;
	}

	wait_ms(100);

	delete usb;

	// USB pins are set to low because computer couldnt't detect reconnection
	DigitalOut dout3(PA_10);
	DigitalOut dout4(PA_11);
	DigitalOut dout5(PA_12);

	dout3 = 0;
	dout4 = 0;
	dout5 = 0;

	wait_ms(100);

	jump();
}

void command_mode(){

#if defined(TARGET_BYZANCE_YODAG2)
	ledRed = BOOTLOADER_LED_ON;
#elif defined(TARGET_BYZANCE_YODAG3E)
	ledBlu = BOOTLOADER_LED_ON;
#endif

	BOOTLOADER_INFO("Now you can type serial commands.\n");
	BOOTLOADER_INFO("Type '%s' for help\n", BOOTLOADER_COMMAND_HELP);

	usb.attach(&received_msg);

	pc->attach(&received_char, Serial::RxIrq);

	while(1){

		// when virtual serial port settings is changed, run bootloader again
		if(welcome){
			welcome = 0;
			bootloader_app();
		}

		if(data_flag){

			#if defined(TARGET_BYZANCE_YODAG2)
				process_command(extmem, intmem, &config, ledSys, serialCmd);
			#elif defined(TARGET_BYZANCE_YODAG3E)
				process_command(extmem, intmem, &config, ledRed, serialCmd);
			#endif

			data_flag = 0;
			serialCmd.clear();
		}

		//ledRed = !ledRed;
		wait_ms(100);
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

void bootloader_print(const char* format, ...){

	char buffer[256];

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	vsnprintf (buffer, 256, format, args);
	va_end (args);

	// menu is written into both interfaces
	if(config.bootloader_report){
		pc->printf(buffer);
		usb.printf(buffer);
	}

}
