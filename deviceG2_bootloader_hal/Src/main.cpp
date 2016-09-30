#include "stm32f0xx_hal.h"

#include "deviceG2_leds.h"
#include "deviceG2_btn.h"

#ifdef __cplusplus
 extern "C" {
#endif

#include "IntMem.h"
#include "intmem_config.h"

//#include "support_functions.h"
#include "build_datetime.h"

// va_args for pc_printf
#include <stdarg.h>


/*
 * DEFINITIONS
 */

#define BOOTLOADER_VERSION_MAJOR	(uint8_t)1
#define BOOTLOADER_VERSION_MINOR	(uint8_t)2
#define BOOTLOADER_VERSION_SUBMINOR	(uint8_t)5

#define BOOTLOADER_MODE_COMMANDS_DELAY_MS	3000

#define __BUILD_ID__ "123456789"

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#define HAL_TICK_DELAY (1000) // 1 ms

#define USRBTN BSP_PB_GetState(BUTTON_USR)

#define DEBUG_ENABLED

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void jump(void);
void Error_Handler(void);

#ifdef DEBUG_ENABLED
void init_uart1(void);
extern "C" void pc_printf(const char* format, ...);
#endif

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

typedef enum
{
	BOOTLOADER_MODE_FLASH		= 0x00,
	BOOTLOADER_MODE_COMMANDS	= 0x01
} BootloaderMode_TypeDef;

BootloaderMode_TypeDef mode;

int main(void){

	HAL_Init();

	#ifdef DEBUG_ENABLED
	init_uart1();
	#endif

	IntMem::init();

	BSP_LED_Init(RED);
	BSP_LED_Init(GREEN);
	BSP_LED_Init(SYS);

	BSP_PB_Init(BUTTON_USR);

	//jump();

	/*
	 * BOOTLOADER START
	 */
	#ifdef DEBUG_ENABLED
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
	//pc_printf("* Welcome to Byzance DEVICE bootloader v%d.%d.%d\n", BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);
	//pc_printf("* Compiled on %02d.%02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	//static char full_id[32];
	//get_full_id(full_id);
	//pc_printf("* FULL ID is %s\n", full_id);
	//pc_printf("* Build ID is %s\n", TOSTRING(__BUILD_ID__));
	#endif

	jump();

	/*
	 * BOOTLOADER_VERSION
	 */
	char bootloader_version[4];
	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_VERSION, bootloader_version, INTMEM_SIZEOF_BOOTLOADER_VERSION);
	if((bootloader_version[0]!='b') || (bootloader_version[1]!=BOOTLOADER_VERSION_MAJOR) || (bootloader_version[2]!=BOOTLOADER_VERSION_MINOR) || (bootloader_version[3]!=BOOTLOADER_VERSION_SUBMINOR)){
		#ifdef DEBUG_ENABLED
		pc_printf("* VERSION update:\n");
		pc_printf("* -prev: %c%d.%d.%d\n", bootloader_version[0], bootloader_version[1], bootloader_version[2], bootloader_version[3]);
		pc_printf("* -new : %c%d.%d.%d\n", 'b', BOOTLOADER_VERSION_MAJOR, BOOTLOADER_VERSION_MINOR, BOOTLOADER_VERSION_SUBMINOR);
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
		pc_printf("* BUILD_ID update:\n");
		pc_printf("* -prev: %s\n", bootloader_build_id);
		pc_printf("* -new : %s\n", (char*)TOSTRING(__BUILD_ID__));
		#endif
		// strlen je +1, kvuli terminacni nule, co se musi taky ulozit
		IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_ID, (char*)TOSTRING(__BUILD_ID__), strlen((char*)TOSTRING(__BUILD_ID__))+1);
	}

	/*
	 * BUILD_TIMESTAMP
	 */
	int bootloader_build_timestamp;
	IntMem::read_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &bootloader_build_timestamp, INTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);

	/*
	struct tm tmp_time;
	tmp_time.tm_year	= __BUILD_YEAR_LEN4__ - 1900;	// years since 1900
	tmp_time.tm_mon		= __BUILD_MONTH__ - 1; 			// months since January 0-11
	tmp_time.tm_mday	= __BUILD_DAY__;
	tmp_time.tm_hour	= __BUILD_HOUR__;
	tmp_time.tm_min		= __BUILD_MINUTE__;
	tmp_time.tm_sec		= __BUILD_SECOND__;
	*/

	time_t unix_time;
	//unix_time= mktime(&tmp_time);

	if(bootloader_build_timestamp!=unix_time){
		#ifdef DEBUG_ENABLED
		pc_printf("* BUILD_TIMESTAMP update:\n");
		pc_printf("* -prev: %u\n", bootloader_build_timestamp);
		pc_printf("* -new : %u\n", unix_time);
		#endif
		// strlen je +1, kvuli terminacni nule, co se musi taky ulozit
		IntMem::write_data(INTPART_CONFIG, INTMEM_OFFSET_BOOTLOADER_BUILD_TIMESTAMP, &unix_time, INTMEM_SIZEOF_BOOTLOADER_BUILD_TIMESTAMP);
	}

	/*
	 * BOOTLOADER START
	 */
	#ifdef DEBUG_ENABLED
	pc_printf("* Mode: \t");
	#endif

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
			// zase zapnu ledku
			BSP_LED_On(RED);
			#ifdef DEBUG_ENABLED
			pc_printf("COMMANDS\n");
			pc_printf("Now you can type serial commands.\n");
			pc_printf("Type 'help' for help\n");
			#endif

			// serial received char interrupt attach
	        //pc.attach(&received_char);

			while(1){

				/*
		    	if(incommingData){

		    		incommingData = 0;

		    		set_of_commands();

		    		serialCmdLen = 0;
		    	}
		    	*/
		    }

		}

	} else {
		mode = BOOTLOADER_MODE_FLASH;
		#ifdef DEBUG_ENABLED
		pc_printf("FLASH\n");
		#endif
	}

	#ifdef DEBUG_ENABLED
	pc_printf("jumping\n");
	#endif
	jump();

	while (1){

		HAL_Delay(100);
	}
}

#ifdef DEBUG_ENABLED
extern "C" void pc_printf(const char* format, ...){

	char buffer[100];

	strcpy(buffer, "whatever\n");

	//va_list arg;
	//va_start (arg, format);
	//sprintf(buffer, format, arg);
	//va_end (arg);

	HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), 200);
}
#endif

#ifdef DEBUG_ENABLED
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

	if (HAL_UART_Init(&huart1) != HAL_OK)
	{
		Error_Handler();
	}

}
#endif

void jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (APPLICATION_ADDRESS + 4);
    JumpToApplication = (pFunction) JumpAddress;

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) APPLICATION_ADDRESS);


    JumpToApplication();
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
void Error_Handler(void)
{
	while(1)
	{
	}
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


    // Enable timer clock
	__TIM1_CLK_ENABLE();

    // Reset timer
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

void HAL_SuspendTick(void)
{
    TimMasterHandle.Instance = TIM1;

    // Disable HAL tick
    __HAL_TIM_DISABLE_IT(&TimMasterHandle, TIM_IT_CC2);
}

void HAL_ResumeTick(void)
{
    TimMasterHandle.Instance = TIM1;

	// Enable HAL tick
	__HAL_TIM_ENABLE_IT(&TimMasterHandle, TIM_IT_CC2);
}

#ifdef __cplusplus
}
#endif
