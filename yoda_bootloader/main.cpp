#include "mbed.h"
#include "ByzanceSpi.h"
#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"
#include "build_datetime.h"
#include "support_functions.h"
#include "YODA_bootloader_defaults.h"
#include "YODA_bootloader_version.h"
#include "Watchdog.h"
#include "struct_binary.h"
#include "struct_config_yoda.h"
#include "support_functions.h"

#include "ByzanceLogger.h"
#include "BootloaderCommander.h"
#include "macros_bootloader.h"

#include "Configurator.h"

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

Serial *dbg;

uint32_t tmp32 = 0;
char buff[64];

typedef enum : unsigned char {
	BOOTLOADER_SOURCE_SERIAL,
	BOOTLOADER_SOURCE_USB
} BootloaderSource_t;

// standard things like bootloader header, informations etc; plaintext for humans
#define BOOTLOADER_BLREPORT(...);		bootloader_print(__VA_ARGS__);

// responses to commands. Support of CRC; for machine processing or for humans
#define BOOTLOADER_RESPONSE(...);		bootloader_response(__VA_ARGS__);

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

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
bool crc_ok();
void jump(void);
void led_blink(void);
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

string cmd;

volatile char				data_flag = 0;

BootloaderCommander commander;

bool crc_required = false;

/*
 * serial RX interrupt callback
 */
void received_char() {
	static char c = 0;
	c = dbg->getc();
	if(c=='\n'){

		if(crc_ok()) {

			// direct response msg to serial
			ByzanceLogger::init(dbg);
			data_flag = 1;

		} else {
			// throw msg away if crc is not correct
		}

	} else if(c=='\r') {
		// ignoruje \r
	} else {
		cmd += c;
	}
}

void received_msg(){
	static char c = 0;
	while(usb.available()){
		c = usb.getc();
		if(c=='\n'){

			if(crc_ok()){

				// direct response msg to usb
				ByzanceLogger::init(&usb);
				data_flag = 1;

			} else {

				// throw msg away if crc is not correct

			}

		} else if(c=='\r') {
			// ignoruje \r
		} else {
			cmd += c;
		}
	}
}

bool crc_ok(){

	// find last #
	size_t pos = cmd.find_last_of("#");

	/*
	 * CRC is not required
	 */
	if(pos==string::npos){

		crc_required = false;

		return true;

	}

	/*
	 * CRC is required
	 */

	// copy from pos+1 (after hashtag) to the end
	string crc = cmd.substr(pos+1);

	// cut off crc from the end of the message
	cmd.assign(cmd.substr(0, pos));

	uint8_t crc_received = 0;

	crc_received = calc_crc(cmd.c_str());

	crc_required = true;

	// todo: check if crc is correct
	// than return false;

	return true;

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


	dbg = new Serial(Y10, Y09);
	dbg->baud(115200);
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
			BOOTLOADER_BLREPORT("**** Extmem init FAIL *****\n");
			ledRed=!ledRed;
			wait_ms(500);
		}
	} while(rc);

	//wait_ms(100);

	do {
		rc = extmem->check_ok();
		if(rc){
			BOOTLOADER_BLREPORT("**** Extmem check FAIL *****\n");
			ledRed=!ledRed;
			wait_ms(500);
		}
	} while(rc);

    /*
     * Init intmem
     */
	intmem->init();

    /*
     * Init configurator
     */
	Configurator::init(extmem);

    /*
     * Init binary manager
     * must be used after config is loaded because of printf blreport flag
     */
    // attach led blink must be used before init becuase there is set_defaults in init
    BinManager::attach_led_blink(&led_blink);
    BinManager::init(extmem, intmem);


    commander.init(extmem, intmem);

    bootloader_app();

}

void bootloader_app(){

	int rc = 0;

	/*
	 * BOOTLOADER START
	 */
	BOOTLOADER_BLREPORT("\n");
	BOOTLOADER_BLREPORT("***************************************************************\n");
	BOOTLOADER_BLREPORT("*\n");
	BOOTLOADER_BLREPORT("* ########  ##    ## ########    ###    ##    ##  ######  ########\n");
	BOOTLOADER_BLREPORT("* ##     ##  ##  ##       ##    ## ##   ###   ## ##    ## ##      \n");
	BOOTLOADER_BLREPORT("* ##     ##   ####       ##    ##   ##  ####  ## ##       ##      \n");
	BOOTLOADER_BLREPORT("* ########     ##       ##    ##     ## ## ## ## ##       ######  \n");
	BOOTLOADER_BLREPORT("* ##     ##    ##      ##     ######### ##  #### ##       ##      \n");
	BOOTLOADER_BLREPORT("* ##     ##    ##     ##      ##     ## ##   ### ##    ## ##      \n");
	BOOTLOADER_BLREPORT("* ########     ##    ######## ##     ## ##    ##  ######  ########\n");
	BOOTLOADER_BLREPORT("* \n");

    /*
    * SET DEFAULT VALUES
    * defaults must be before version change check
    * because for the first time there is 0xFF in whole memory
    * and in change check it wants to show string and fails because there is no null byte
    */
    set_defaults(extmem, "* ");

    /*
	 * CHECK IF BOOTLOADER HAS CHANGED
	 */
    rc = BinManager::fix_bootloader(BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
    if(rc==BINMGR_FIXED){
    	BOOTLOADER_BLREPORT("* Bootloader has changed (PROBABLY PROGRAMMED VIA ST-LINK)\n");
    }

	BOOTLOADER_BLREPORT("* Welcome to %s %c%d.%d.%d\n", TOSTRING_TARGET(__BUILD_TARGET__), BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
	BOOTLOADER_BLREPORT("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	char full_id[32];
	get_fullid(full_id);
	BOOTLOADER_BLREPORT("* FULL ID is %s\n", full_id);
	char mac_addr[64];
	get_mac_address(mac_addr);
	BOOTLOADER_BLREPORT("* MAC address is %s\n", mac_addr);

	Configurator::get_alias(buff);
	BOOTLOADER_BLREPORT("* Alias is %s\n", buff);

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
	Configurator::get_autobackup(&tmp32);
	if(tmp32) {
		BOOTLOADER_BLREPORT("* Autobackup: \tON\n");
	} else {
		BOOTLOADER_BLREPORT("* Autobackup: \tOFF\n");
	}

	/*
	 * RESTARTBL
	 */
	Configurator::get_restartbl(&tmp32);
	if(tmp32) {
		BOOTLOADER_BLREPORT("* Restart BL: \tON\n");
		if(!mode){
			mode=BOOTLOADER_MODE_COMMANDS;
			rc = Configurator::set_restartbl(0);
			if(rc){
				BOOTLOADER_BLREPORT("* Yoda config save: \terror #%d\n", rc);
				 while(1);
			}
		}
	} else {
		BOOTLOADER_BLREPORT("* Restart BL: \tOFF\n");
	}

	/*
	 * PREVIOUS LAUNCH CHECK
	 */
	Configurator::get_launched(&tmp32);
	if(tmp32) {
		BOOTLOADER_BLREPORT("* Prev. launch: \tERROR (%d)\n", tmp32);

		// if binary launch failed, attemp to to run restore in all cases
		// in restore process is checked validity of backup file
		if(!mode){
			mode=BOOTLOADER_MODE_RESTORE;
		}

	} else {
		BOOTLOADER_BLREPORT("* Prev. launch: \tOK\n");
	}

	/*
	 * CONFIGURED CHECK
	 */
	Configurator::get_configured(&tmp32);
	if(tmp32) {
		BOOTLOADER_BLREPORT("* Configured: \tTRUE\n");
	} else {
		BOOTLOADER_BLREPORT("* Configured: \tFALSE\n");
		if(!mode){
			mode=BOOTLOADER_MODE_COMMANDS;
		}
	}

	/*
	 * FLASH FLAG CHECK
	 */
	Configurator::get_flashflag(&tmp32);
	if(tmp32) {
		BOOTLOADER_BLREPORT("* Flash flag: \tPRESENT\n");
		if(!mode){
			mode = BOOTLOADER_MODE_FLASH;
		}
	} else	{
		BOOTLOADER_BLREPORT("* Flash flag: \tMISSING\n");
	}

    /*
     * If there is main app, on the begin of INTPART_FIRMWARE part there is value 0x20020000
     */
	uint32_t app_data = *(uint32_t *)(INTPART_FIRMWARE);
    if(app_data == 0xFFFFFFFF){
    	BOOTLOADER_BLREPORT("* Main APP: \tMISSING\n");
    	if(!mode){
    		mode = BOOTLOADER_MODE_COMMANDS;
    	}
    } else {
    	BOOTLOADER_BLREPORT("* Main APP: \tPRESENT\n");
    }

    /*
     * Firmware is trusted?
     */
	Configurator::get_trusted(&tmp32);
	switch(tmp32) {
	case TRUSTED_NONE:
		BOOTLOADER_BLREPORT("* Trusted: \t\tNONE\n");
		break;
	case TRUSTED_CONNECTED:
		BOOTLOADER_BLREPORT("* Trusted: \t\tCONNECTED\n");
		break;
	case TRUSTED_VERIFIED:
		BOOTLOADER_BLREPORT("* Trusted: \t\tVERIFIED\n");
		break;
	default:
		BOOTLOADER_BLREPORT("* Trusted: \t\tERROR\n");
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
		BOOTLOADER_BLREPORT("* Mode: \t\tJUMP\n");
		break;
	case BOOTLOADER_MODE_FLASH:
		BOOTLOADER_BLREPORT("* Mode: \t\tFLASH\n");
		break;
	case BOOTLOADER_MODE_RESTORE:
		BOOTLOADER_BLREPORT("* Mode: \t\tRESTORE\n");
		break;
	case BOOTLOADER_MODE_COMMANDS:
		BOOTLOADER_BLREPORT("* Mode: \t\tCOMMANDS\n");
		break;
	case BOOTLOADER_MODE_WIFIAP:
		BOOTLOADER_BLREPORT("* Mode: \t\tWIFI_AP\n");
		break;
	case BOOTLOADER_MODE_FACTORY:
		BOOTLOADER_BLREPORT("* Mode: \t\tFACTORY\n");
		break;
	default:
		BOOTLOADER_BLREPORT("* Mode: \t\tERROR\n");
		if(!mode){
			mode=BOOTLOADER_MODE_COMMANDS;
		}
	}

	/*
	 * FLASH/BACKUP/RESTORE PROCESS
	 */
	if(mode==BOOTLOADER_MODE_FLASH){

		// flash process
		BinManager::flash_firmware(MODE_FLASH);

		Configurator::set_flashflag(0, false);
		Configurator::set_launched(1, false);
		rc = Configurator::set_trusted(0, true);
		if(rc){
			BOOTLOADER_BLREPORT("* Yoda config save: \terror #%d\n", rc);
			 while(1);
		} else {
			BOOTLOADER_BLREPORT("* Flash flag:\tERASED\n");
			BOOTLOADER_BLREPORT("* Flashing \tDONE\n");
			BOOTLOADER_BLREPORT("* Flag 'launched' set\n");
		}

	} else if (mode==BOOTLOADER_MODE_RESTORE){
		// restore process
		rc = BinManager::flash_firmware(MODE_RESTORE);

		BOOTLOADER_BLREPORT("* Restore \t");
		if(rc){
			BOOTLOADER_BLREPORT("ERROR\n");
		} else {
			BOOTLOADER_BLREPORT("DONE\n");
		}

	} else if (mode==BOOTLOADER_MODE_COMMANDS){

		command_mode();

	} else if (mode==BOOTLOADER_MODE_FACTORY){

		// TODO: FORMAT EXTMEM
		// commander::format();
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
    	BOOTLOADER_BLREPORT("* Main APP: \tERROR\n");
    	command_mode();
    }

	/*
	 * Watchdog enable
	 */
    // must check for wd_times bigger than 0,
    // otherwise bootloader will fail because of diving by 0 while configuring wd
    uint32_t tmp32b = 0;

    Configurator::get_wdtime(&tmp32);
    Configurator::get_wdenable(&tmp32b);

    if((tmp32)&&(tmp32b)){

    	Watchdog wd;
    	wd.configure((float)tmp32);
    	BOOTLOADER_BLREPORT("* Watchdog enabled and configured to %d seconds\n", (int)tmp32);
    } else {
    	BOOTLOADER_BLREPORT("* Watchdog disabled\n");
    }

    BOOTLOADER_BLREPORT("* Jump to 0x%08X\n", INTPART_FIRMWARE);
	BOOTLOADER_BLREPORT("***************************************************************\n");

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

	BOOTLOADER_BLREPORT("* Now you can type serial commands.\n");
	BOOTLOADER_BLREPORT("* Type 'help' for help\n");

	usb.attach(&received_msg);

	dbg->attach(&received_char, Serial::RxIrq);

	char resp[1024];

	uint8_t crc8 = 0;

	while(1){

		// when virtual serial port settings is changed, run bootloader again
		if(welcome){
			welcome = 0;
			bootloader_app();
		}

		if(data_flag){

			/*
			 * parse returns 1 - ok, -1 - error, 0 - no response in resp
			 */
			if(commander.parse(cmd, resp)){

				// remove all cr/lf characters
				trim_crlf(resp);

				// send response
				ByzanceLogger::log(resp);

				// add crc to the end if required
				if(crc_required){
					crc8 = calc_crc(resp);
					ByzanceLogger::log("#%02X", crc8);
				}

				ByzanceLogger::log("\n");
			}

			data_flag = 0;
			cmd.clear();
		}

		//ledRed = !ledRed;
		//wait_ms(100);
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

void led_blink(){
	ledRed =! ledRed;
}

void bootloader_print(const char* format, ...){

	char buffer[256];
	uint8_t crc8;
	char tmp[8];

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	vsnprintf (buffer, 256, format, args);
	va_end (args);

	// menu is written into both interfaces
	Configurator::get_blreport(&tmp32);
	if(tmp32){
		dbg->printf(buffer);
		usb.printf(buffer);
	}

}
