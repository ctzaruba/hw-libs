/*
 * DEFINITIONS
 */

#define BOOTLOADER_VERSION_MAJOR	(uint8_t)1
#define BOOTLOADER_VERSION_MINOR	(uint8_t)2
#define BOOTLOADER_VERSION_SUBMINOR	(uint8_t)5

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	3000

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

typedef enum
{
	BOOTLOADER_MODE_FLASH		= 0x00,
	BOOTLOADER_MODE_COMMANDS	= 0x01
} BootloaderMode_TypeDef;

#define DEBUG_ENABLED

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#include "mbed.h"

#include "IntMem.h"
#include "intmem_config.h"

#include "build_datetime.h"
#include "support_functions.h"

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

uint32_t i = 0;
uint32_t j = 0;

#ifdef DEBUG_ENABLED
// pro BUSKITG2 a WRLSKITG2 je TX=X11 a RX=X09
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

DigitalIn usrBtn(USER_BUTTON);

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
char tmpBuffer[128];
volatile char incommingData = 0;
char c = 0;
int  cCnt = 0;

//IntMem *intmem;

uint8_t fwbuffer0[ADDR_FLASH_DEVICE_PAGE_SIZE];
uint8_t fwbuffer1[ADDR_FLASH_DEVICE_PAGE_SIZE];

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

	#ifdef DEBUG_ENABLED
	pc.baud(115200);
	#endif

	/*
	 * BOOTLOADER START
	 */
	#ifdef DEBUG_ENABLED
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
	pc.printf("* Welcome to Byzance DEVICE bootloader v%d.%d.%d\n", BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);
	pc.printf("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	static char full_id[32];
	get_full_id(full_id);
	pc.printf("* FULL ID is %s\n", full_id);
	pc.printf("* Build ID is %s\n", TOSTRING(__BUILD_ID__));
	#endif

	/*
	 * INTERNAL FLASH CHECK
	 * oproti Yoda bootloaderu tady neni treba delat kontrolu intmem.
	 * pokud není intmem v poradku, tak je procesor v prdeli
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
	 * BYTE 0 - ASCII ZNAK 'b' (0x62), u Yody B (0x42)
	 * BYTE 1 - BOOTLOADER_VERSION_MAJOR
	 * BYTE 2 - BOOTLOADER_VERSION_MINOR
	 * BYTE 3 - BOOTLOADER_VERSION_SUBMINOR
	 *
	 * BUILD_ID:
	 * maximalne INTMEM_SIZEOF_BOOTLOADER_BUILD_ID ASCII znaku
	 *
	 * BUILD_TIMESTAMP:
	 * unix timestamp, kdy byl bootloader vybuildeny
	 */

	/*
	 * BOOTLOADER_VERSION
	 */
	char bootloader_version[4];
	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
	if((bootloader_version[0]!='b') || (bootloader_version[1]!=BOOTLOADER_VERSION_MAJOR) || (bootloader_version[2]!=BOOTLOADER_VERSION_MINOR) || (bootloader_version[3]!=BOOTLOADER_VERSION_SUBMINOR)){
		#ifdef DEBUG_ENABLED
		pc.printf("* VERSION update:\n");
		pc.printf("* -prev: %c%d.%d.%d\n", bootloader_version[0], bootloader_version[1], bootloader_version[2], bootloader_version[3]);
		pc.printf("* -new : %c%d.%d.%d\n", 'b', BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);
		#endif
		bootloader_version[0]='b';
		bootloader_version[1]=BOOTLOADER_VERSION_MAJOR;
		bootloader_version[2]=BOOTLOADER_VERSION_MINOR;
		bootloader_version[3]=BOOTLOADER_VERSION_SUBMINOR;
		IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
	}

	/*
	 * BUILD_ID
	 */
	char bootloader_build_id[INTMEM_SIZEOF_BOOTLOADER_BUILD_ID];
	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_ID, bootloader_build_id, INTMEM_SIZEOF_BOOTLOADER_BUILD_ID);
	if(strcmp(bootloader_build_id, (char*)TOSTRING(__BUILD_ID__))!=0){
		#ifdef DEBUG_ENABLED
		pc.printf("* BUILD_ID update:\n");
		pc.printf("* -prev: %s\n", bootloader_build_id);
		pc.printf("* -new : %s\n", (char*)TOSTRING(__BUILD_ID__));
		#endif
		// strlen je +1, kvuli terminacni nule, co se musi taky ulozit
		IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_ID, (char*)TOSTRING(__BUILD_ID__), strlen((char*)TOSTRING(__BUILD_ID__))+1);
	}

	/*
	 * BUILD_TIMESTAMP
	 */
	int bootloader_build_timestamp;
	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &bootloader_build_timestamp, INTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);

	struct tm tmp_time;
	tmp_time.tm_year	= __BUILD_YEAR_LEN4__ - 1900;	// years since 1900
	tmp_time.tm_mon		= __BUILD_MONTH__ - 1; 			// months since January 0-11
	tmp_time.tm_mday	= __BUILD_DAY__;
	tmp_time.tm_hour	= __BUILD_HOUR__;
	tmp_time.tm_min		= __BUILD_MINUTE__;
	tmp_time.tm_sec		= __BUILD_SECOND__;

	time_t unix_time = mktime(&tmp_time);

	if(bootloader_build_timestamp!=unix_time){
		#ifdef DEBUG_ENABLED
		pc.printf("* BUILD_TIMESTAMP update:\n");
		pc.printf("* -prev: %u\n", bootloader_build_timestamp);
		pc.printf("* -new : %u\n", unix_time);
		#endif
		// strlen je +1, kvuli terminacni nule, co se musi taky ulozit
		IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &unix_time, INTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);
	}

	/*
	 * BOOTLOADER START
	 */
	#ifdef DEBUG_ENABLED
	pc.printf("* Mode: \t");
	#endif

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
			}
		}

		if(mode == BOOTLOADER_MODE_COMMANDS){
			// zase zapnu ledku
			ledRed = 1;
			#ifdef DEBUG_ENABLED
			pc.printf("COMMANDS\n");
			#endif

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

		}

	} else {
		mode = BOOTLOADER_MODE_FLASH;
		#ifdef DEBUG_ENABLED
		pc.printf("FLASH\n");
		#endif
	}

	/*
	 * FLAGS READING
	 */

	if(mode==BOOTLOADER_MODE_FLASH){

		IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_FLASHFLAG, &flashFlag, INTMEM_SIZEOF_FLASHFLAG);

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
			bootloader_end();
		}
	}

	/*
	 * MCU FLASH
	 */

	// reads out future program size from external flash
	if(mode == BOOTLOADER_MODE_FLASH){
		#ifdef DEBUG_ENABLED
		pc.printf("* New firmware size:\n");
		#endif
		IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &program_size_new, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);
	}

	#ifdef DEBUG_ENABLED
	pc.printf("* (hex) %08X (bytes)\n", program_size_new);
	pc.printf("* (dec) %08d (bytes)\n", program_size_new);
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
	if(program_size_new == 0x00000000)
	{
		#ifdef DEBUG_ENABLED
		pc.printf("ERROR\n");
		#endif
		bootloader_end();
	}

	// internal memory is erased
	else if(program_size_new == 0xFFFFFFFF)
	{
		#ifdef DEBUG_ENABLED
		pc.printf("ERROR\n");
		#endif
		bootloader_end();
	}

	// future program size must be equal od smaller than MCU application sector
	else if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)>=(uint32_t)(program_size_new))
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
		bootloader_end();
	}

	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE, &program_size_actual, INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE);

	// MCU program size is not set -> assume to full MCU flash size
	if((program_size_actual == 0x00000000)||(program_size_actual == 0xFFFFFFFF))
	{
		#ifdef DEBUG_ENABLED
		pc.printf("* MCU program size not set (%d).\n", program_size_actual);
		pc.printf("* Backing up all.\n");
		#endif
	}

	else if((uint32_t)(USER_FLASH_END_ADDRESS - APPLICATION_ADDRESS)<(uint32_t)(program_size_actual))
	{
		#ifdef DEBUG_ENABLED
		pc.printf("* MCU program size TOO BIG (%08X)\n", program_size_actual);
		#endif

		bootloader_end();
	}

	// everything is OK
	else
	{

		#ifdef DEBUG_ENABLED
		pc.printf("* Actual program size = %d\n", program_size_actual);
		#endif
	}

	#ifdef DEBUG_ENABLED
	pc.printf("***************************************************************\n");
	pc.printf("* FLASH PAGE SWAP process start\n");
	pc.printf("***************************************************************\n");
	#endif

	uint32_t bigger = 0;

	if(program_size_actual>program_size_new){
		bigger = program_size_actual;
	} else {
		bigger = program_size_new;
	}

	pc.printf("* Bigger = %d\n", bigger);

	numOfProgramPages = bigger/ADDR_FLASH_DEVICE_PAGE_SIZE;
	if(bigger%ADDR_FLASH_DEVICE_PAGE_SIZE) numOfProgramPages++;

	pc.printf("* pages=%d\n", numOfProgramPages);

	for(i=0; i<numOfProgramPages; i++){

		// načte z každého firmware 2 KiB
		IntMem::read_data(INTPART_DEVICE_FIRMWARE, i*ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer0, ADDR_FLASH_DEVICE_PAGE_SIZE);
		IntMem::read_data(INTPART_BACKUP_FIRMWARE, i*ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer1, ADDR_FLASH_DEVICE_PAGE_SIZE);

		// maže po 2KiB
		IntMem::erase(INTPART_DEVICE_FIRMWARE+i*ADDR_FLASH_DEVICE_PAGE_SIZE, INTPART_DEVICE_FIRMWARE+(i+1)*ADDR_FLASH_DEVICE_PAGE_SIZE);
		IntMem::erase(INTPART_BACKUP_FIRMWARE+i*ADDR_FLASH_DEVICE_PAGE_SIZE, INTPART_BACKUP_FIRMWARE+(i+1)*ADDR_FLASH_DEVICE_PAGE_SIZE);

		// zapíše prohozeně 2 KiB
		// potom měnit poslední parametr, nebo smazat erase příkazy
		IntMem::write_data(INTPART_DEVICE_FIRMWARE, i*ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer1, ADDR_FLASH_DEVICE_PAGE_SIZE);
		IntMem::write_data(INTPART_BACKUP_FIRMWARE, i*ADDR_FLASH_DEVICE_PAGE_SIZE, fwbuffer0, ADDR_FLASH_DEVICE_PAGE_SIZE);

		pc.printf("* page=%d swapped\n", i);

		ledGrn = !ledGrn;
	}

	/*
	 * FLAGS SWAPPING
	 */

	uint32_t program_size_tmp = 0;

	program_size_tmp = program_size_new;
	program_size_new = program_size_actual;
	program_size_actual = program_size_tmp;

	// ulozi aktualni velikost prohozenych binarek do interni pameti
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &program_size_new, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE, &program_size_actual, INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE);

	#ifdef DEBUG_ENABLED
	pc.printf("* New program size is %d bytes\n", program_size_new);
	pc.printf("* Actual program size is %d bytes\n", program_size_actual);
	#endif

	flashFlag = 0;
	IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_FLASHFLAG, &flashFlag, INTMEM_SIZEOF_FLASHFLAG);
	#ifdef DEBUG_ENABLED
	pc.printf("* Flash flag:\tERASED\n");
	pc.printf("* Flashing \tDONE\n");
	#endif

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

	#ifdef DEBUG_ENABLED
	pc.printf("* Jumping to main app (addr 0x%08X)\n", APPLICATION_ADDRESS);
	pc.printf("***************************************************************\n");
	#endif

	ledRed = 0;
	ledSys = 0;
	ledGrn = 0;

	wait_ms(10);

	jump();
}

void set_of_commands(){

	// help
	if (strncmp(serialCmd, "help", 4) == 0){
		pc.printf("*** available commands ***\n");
		pc.printf("help\n");
		pc.printf("get_fullid\n");
		pc.printf("intmem_format\n");
		pc.printf("get_list\n");
		pc.printf("restart\n");
		pc.printf("========================\n");

	// prints device full id
	} else if(strncmp(serialCmd, "get_fullid", 10) == 0){
		pc.printf("fullid=not implemented yet\n");
		pc.printf("========================\n");

	// formats internal memory except of bootloader
	} else if (strncmp(serialCmd, "intmem_format", 13) == 0){
		pc.printf("formatting... It can take few seconds; wait until done:\n");
		pc.printf("Not implemented yet\n");
		pc.printf("done!\n");
		pc.printf("========================\n");

	// list of all settings
	} else if (strncmp(serialCmd, "get_list", 4) == 0){
		pc.printf("List of settings:\n");
		pc.printf("Not implemented yet\n");
		pc.printf("========================\n");

	// restart
	} else if(strncmp(serialCmd, "restart", 5) == 0){
		pc.printf("restarting...\n");
		pc.printf("========================\n");
		wait_ms(100);
		HAL_NVIC_SystemReset();

	// unsupported command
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
