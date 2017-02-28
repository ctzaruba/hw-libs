#include "main.h"

/*
 * DEFINITIONS
 */

#define BOOTLOADER_VERSION_NAME		(uint8_t)'b'
#define BOOTLOADER_VERSION_MAJOR	(uint8_t)2
#define BOOTLOADER_VERSION_MINOR	(uint8_t)0
#define BOOTLOADER_VERSION_PATCH	(uint8_t)1

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	3000

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#define HAL_TICK_DELAY (1000) // 1 ms

#define USRBTN BSP_PB_GetState(BUTTON_USR)

#define DEBUG_ENABLED


/*
 * HANDLERS
 */
UART_HandleTypeDef huart1;
TIM_HandleTypeDef TimMasterHandle;

/*
 * GLOBAL VARIABLES
 */
uint32_t PreviousVal = 0;
char buffer[100];

uint32_t rc = 0;
IntMem *intmem;

typedef enum
{
	BOOTLOADER_MODE_FLASH		= 0x00,
	BOOTLOADER_MODE_COMMANDS	= 0x01
} BootloaderMode_TypeDef;

BootloaderMode_TypeDef mode;

char serialCmd[128];
int	serialCmdLen = 0;
char tmpBuffer[128];
volatile char incommingData = 0;
char c = 0;
int  cCnt = 0;

void receive_char(uint8_t c) {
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

int main(void){

	//std::string david;

	//david.assign("Ahoj\n");

	HAL_Init();

	#ifdef DEBUG_ENABLED
	init_uart1();
	#endif

	intmem -> init();

	BSP_LED_Init(RED);
	BSP_LED_Init(GREEN);
	BSP_LED_Init(SYS);

	BSP_LED_On(RED);
	BSP_LED_Off(GREEN);
	BSP_LED_Off(SYS);

	BSP_PB_Init(BUTTON_USR);

	struct_config_device config;
	rc = intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_device));
    if(rc){
      pc_printf("* Yoda config load: \terror #%d\n", rc);
      while(1);
    }

	/*
	 * BOOTLOADER START
	 */
	pc_printf("***************************************************************\n");
	pc_printf("*\n");
	pc_printf("* ########  ##    ## ########    ###    ##    ##  ######  ########\n");
	pc_printf("* ##     ##  ##  ##       ##    ## ##   ###   ## ##    ## ##      \n");
	pc_printf("* ##     ##   ####       ##    ##   ##  ####  ## ##       ##      \n");
	pc_printf("* ########     ##       ##    ##     ## ## ## ## ##       ######  \n");
	pc_printf("* ##     ##    ##      ##     ######### ##  #### ##       ##      \n");
	pc_printf("* ##     ##    ##     ##      ##     ## ##   ### ##    ## ##      \n");
	pc_printf("* ########     ##    ######## ##     ## ##    ##  ######  ########\n");
	pc_printf("* \n");
	pc_printf("* Welcome to Byzance DEVICE bootloader %c%d.%d.%d\n", BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
	pc_printf("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);

    /*
    * SET DEFAULT VALUES
    * defaults must be before version change check
    * because for the first time there is 0xFF in whole memory
    * and in change check it wants to show string and fails because there is no null byte
    */
	set_defaults(intmem, "* ");

	/*
	 * CHECK IF BOOTLOADER HAS CHANGED
	 */
	// load binary from extmem
	struct_binary bin_bootloader;
	intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_bootloader, sizeof(struct_binary));

	// construct local binary
	struct_binary bin_current;
	struct_clean(&bin_current, sizeof(struct_binary));
	bin_current.version_name	= BOOTLOADER_VERSION_NAME;
	bin_current.version_major	= BOOTLOADER_VERSION_MAJOR;
	bin_current.version_minor	= BOOTLOADER_VERSION_MINOR;
	bin_current.version_patch	= BOOTLOADER_VERSION_PATCH;
	bin_current.crc = 0;
	bin_current.size = 0;
	bin_current.timestamp = 0;
	char buffer[32];
	sprintf(buffer, "%c%d.%d.%d", BOOTLOADER_VERSION_NAME, BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_PATCH);
	strcpy(bin_current.build_id, buffer);
	strcpy(bin_current.name, buffer);

	rc = struct_compare(&bin_bootloader, &bin_current, sizeof(struct_binary));
	if(rc!=0){
		pc_printf("* Bootloader has changed (diff=%d)(PROBABLY PROGRAMMED VIA ST-LINK)\n", rc);
		pc_printf("* OLD:\n");
		show_binary_info(&bin_bootloader, "* -");
		pc_printf("* NEW:\n");
		show_binary_info(&bin_current, "* -");
		rc = intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BOOTLOADER, &bin_current, sizeof(struct_binary));
		if(rc){
			pc_printf("* Version update ERROR #%d\n", rc);
		} else {
			pc_printf("* Version update OK\n");
		}
	}

    /*
     *	SHOW IMPORTANT FLAGS
     */

	/*
	 * PREVIOUS LAUNCH CHECK
	 */
	pc_printf("* Prev. launch: \t");
	if(config.launched){
		pc_printf("ERROR (%d)\n", config.launched);
		// todo: swap process
	} else {
		pc_printf("OK\n");
	}

	/*
	 * BOOTLOADER START
	 */
	if(USRBTN){

		uint32_t start = HAL_GetTick();

		// dokud držím tlačítko, program čeká
		while(USRBTN){

			// po BOOTLOADER_MODE_COMMANDS_DELAY_MS
			// milisekundách se přepneme do módu příkazů
			if((HAL_GetTick()-start)>BOOTLOADER_MODE_COMMANDS_DELAY_MS){
				// zhasnu ledku, abych věděl, že už jsem v módu příkazů
				// po puštění tlačítka ju zase zapnu, aby bylo jasné, že jsem v bootloaderu
				BSP_LED_Off(RED);
				mode = BOOTLOADER_MODE_COMMANDS;
			}
		}

		if(mode == BOOTLOADER_MODE_COMMANDS){
			command_mode();
		}

	} else {
		mode = BOOTLOADER_MODE_FLASH;
		#ifdef DEBUG_ENABLED
		pc_printf("* Mode: \t\tFLASH\n");
		#endif
	}

	/*
	 * FLAGS READING
	 */

	if(mode==BOOTLOADER_MODE_FLASH){

		//config.flashflag = 0;
		//intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_CONFIGURATION, &config, sizeof(struct_config_device));

		pc_printf("* Flash flag: \t");

		// flash flag is PRESENT
		// flashing will follow
		if(config.flashflag == 1)
		{
			pc_printf("PRESENT\n");

			// swap process
			swap_device_firmware(intmem);
		}

		// flash flag is MISSING
		// jump to application address defined in APPLICATION_ADDRESS
		else
		{
			pc_printf("MISSING\n");
		}

		bootloader_end();
	}


	//HAL_NVIC_SystemReset(); // TODO: možná to může zvýšit spolehlivost nabíhání eth
	bootloader_end();

	// sem by se to nikdy nemělo dostat :)
	while (1);
}

void command_mode(){
	// zase zapnu ledku
	BSP_LED_On(RED);

	pc_printf("COMMANDS\n");
	pc_printf("Now you can type serial commands.\n");
	pc_printf("Type 'help' for help\n");

	// serial received char interrupt attach
    uint8_t znak;

	while(1){

		if(HAL_UART_Receive(&huart1, &znak, 1, 10)==HAL_OK)	receive_char(znak);

    	if(incommingData){

    		incommingData = 0;

    		process_command(intmem, serialCmd);

    		serialCmdLen = 0;
    	}
    }
}

void bootloader_end(){

    /*
     * standardně pokud naformátuju paměť a za bootloaderem
     * není žádná další aplikace, tak má app_data hodnotu 0x00000000
     *
     * v normálním případě je tam číslo 0x20020000 (kdoví, jestli se na to můžeme spolehnout)
     */

	uint32_t app_data = *(uint32_t *)(INTPART_FIRMWARE);
    if(app_data == 0xFFFFFFFF){
		#ifdef DEBUG_ENABLED
    	pc_printf("ERROR: There is no application on address 0x%08X\n", INTPART_FIRMWARE);
    	pc_printf("waiting...\n");
		#endif
    	BSP_LED_Off(RED);
    	BSP_LED_Off(GREEN);
    	BSP_LED_Off(SYS);
    	while(1){
    		BSP_LED_Toggle(RED);
    		BSP_LED_Toggle(GREEN);
    		BSP_LED_Toggle(SYS);
    		HAL_Delay(500);
    	}
    }

	#ifdef DEBUG_ENABLED
	pc_printf("* Jumping to main app (addr 0x%08X)\n", INTPART_FIRMWARE);
	pc_printf("***************************************************************\n");
	#endif

	BSP_LED_Off(RED);
	BSP_LED_Off(GREEN);
	BSP_LED_Off(SYS);

	HAL_Delay(10);

	jump();
}

void pc_printf(const char* format, ...){

	char buffer[100];

	va_list arg;
	va_start (arg, format);
	vsprintf(buffer, format, arg);
	HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), 200);
	va_end (arg);
}

void init_uart1(void)
{

	__HAL_RCC_USART1_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();

	/*
	 * USART1 GPIO Configuration
	 * PA9     ------> USART1_TX
	 * PA10     ------> USART1_RX
	*/
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF1_USART1;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	huart1.Instance = USART1;		// RS485 = USART2, debug = USART1
	huart1.Init.BaudRate = 115200;
	huart1.Init.WordLength = UART_WORDLENGTH_8B;
	huart1.Init.StopBits = UART_STOPBITS_1;
	huart1.Init.Parity = UART_PARITY_NONE;
	huart1.Init.Mode = UART_MODE_TX_RX;
	huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart1.Init.OverSampling = UART_OVERSAMPLING_16;
	huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
	huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

	HAL_UART_Init(&huart1);

}

void jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    HAL_Delay(100);

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (INTPART_FIRMWARE + 4);
    JumpToApplication = (pFunction) JumpAddress;

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) INTPART_FIRMWARE);


    JumpToApplication();
}

// Used for mbed timeout (channel 1) and HAL tick (channel 2)
extern "C" void TIM1_CC_IRQHandler(void)
{
    //uint16_t cval = TIM_MST->CNT;
    TimMasterHandle.Instance = TIM1;

    // Channel 2 for HAL tick
    if (__HAL_TIM_GET_FLAG(&TimMasterHandle, TIM_FLAG_CC2) == SET) {

        if (__HAL_TIM_GET_IT_SOURCE(&TimMasterHandle, TIM_IT_CC2) == SET) {
            __HAL_TIM_CLEAR_IT(&TimMasterHandle, TIM_IT_CC2);
            uint32_t val = __HAL_TIM_GetCounter(&TimMasterHandle);
            if ((val - PreviousVal) >= HAL_TICK_DELAY) {
                // Increment HAL variable
                HAL_IncTick();
                // Prepare next interrupt
                __HAL_TIM_SetCompare(&TimMasterHandle, TIM_CHANNEL_2, val + HAL_TICK_DELAY);
                PreviousVal = val;
            }
        }
    }
}

// Reconfigure the HAL tick using a standard timer instead of systick.
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority) {

	__TIM1_CLK_ENABLE();
	__TIM1_FORCE_RESET();
	__TIM1_RELEASE_RESET();

    // Update the SystemCoreClock variable
    SystemCoreClockUpdate();

    // Configure time base
    TimMasterHandle.Instance			= TIM1;
    TimMasterHandle.Init.Period			= 0xFFFF;
    TimMasterHandle.Init.Prescaler		= (uint32_t)(SystemCoreClock / 1000000) - 1; // 1 us tick
    TimMasterHandle.Init.ClockDivision	= 0;
    TimMasterHandle.Init.CounterMode	= TIM_COUNTERMODE_UP;
    HAL_TIM_Base_Init(&TimMasterHandle);

    // Configure output compare channel 2 for HAL tick
    HAL_TIM_OC_Start(&TimMasterHandle, TIM_CHANNEL_2);
    PreviousVal = __HAL_TIM_GetCounter(&TimMasterHandle);
    __HAL_TIM_SetCompare(&TimMasterHandle, TIM_CHANNEL_2, PreviousVal + HAL_TICK_DELAY);

    NVIC_EnableIRQ(TIM1_CC_IRQn);
    NVIC_SetPriority(TIM1_CC_IRQn, 1);

    // Enable interrupts
    __HAL_TIM_ENABLE_IT(&TimMasterHandle, TIM_IT_CC2); // For HAL tick

    // Enable timer
    HAL_TIM_Base_Start(&TimMasterHandle);

    return HAL_OK;
}

void HAL_SuspendTick(void){
    TimMasterHandle.Instance = TIM1;
    __HAL_TIM_DISABLE_IT(&TimMasterHandle, TIM_IT_CC2);
}

void HAL_ResumeTick(void){
    TimMasterHandle.Instance = TIM1;
	__HAL_TIM_ENABLE_IT(&TimMasterHandle, TIM_IT_CC2);
}
