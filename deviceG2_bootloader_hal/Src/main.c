/**
  ******************************************************************************
  * File Name          : main.c
  * Description        : Main program body
  ******************************************************************************
  *
  * COPYRIGHT(c) 2016 STMicroelectronics
  *
  * Redistribution and use in source and binary forms, with or without modification,
  * are permitted provided that the following conditions are met:
  *   1. Redistributions of source code must retain the above copyright notice,
  *      this list of conditions and the following disclaimer.
  *   2. Redistributions in binary form must reproduce the above copyright notice,
  *      this list of conditions and the following disclaimer in the documentation
  *      and/or other materials provided with the distribution.
  *   3. Neither the name of STMicroelectronics nor the names of its contributors
  *      may be used to endorse or promote products derived from this software
  *      without specific prior written permission.
  *
  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
  * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
  * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_tim.h"

#include <string.h>

UART_HandleTypeDef huart2;

TIM_HandleTypeDef TimMasterHandle;
uint32_t PreviousVal = 0;

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS   	((uint32_t) 0x08010000)
#endif

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void jump(void);

//void SystemClock_Config(void);
void Error_Handler(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);

void timer_update_irq_handler(void);
void timer_oc_irq_handler(void);

void jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (APPLICATION_ADDRESS + 4);
    JumpToApplication = (pFunction) JumpAddress;

#ifdef NEPOUZIJEME
    NonMaskableInt_IRQn         = -14,    /*!< 2 Non Maskable Interrupt                                        */
    HardFault_IRQn              = -13,    /*!< 3 Cortex-M0 Hard Fault Interrupt                                */
    SVC_IRQn                    = -5,     /*!< 11 Cortex-M0 SV Call Interrupt                                  */
    PendSV_IRQn                 = -2,     /*!< 14 Cortex-M0 Pend SV Interrupt                                  */
    SysTick_IRQn                = -1,     /*!< 15 Cortex-M0 System Tick Interrupt                              */

  /******  STM32F0 specific Interrupt Numbers ******************************************************************/
    WWDG_IRQn                   = 0,      /*!< Window WatchDog Interrupt                               */
    RTC_IRQn                    = 2,      /*!< RTC Interrupt through EXTI Lines 17, 19 and 20                  */
    FLASH_IRQn                  = 3,      /*!< FLASH global Interrupt                                          */
    RCC_IRQn                    = 4,      /*!< RCC global Interrupt                                            */
    EXTI0_1_IRQn                = 5,      /*!< EXTI Line 0 and 1 Interrupt                                     */
    EXTI2_3_IRQn                = 6,      /*!< EXTI Line 2 and 3 Interrupt                                     */
    EXTI4_15_IRQn               = 7,      /*!< EXTI Line 4 to 15 Interrupt                                     */
    DMA1_Channel1_IRQn          = 9,      /*!< DMA1 Channel 1 Interrupt                                        */
    DMA1_Channel2_3_IRQn        = 10,     /*!< DMA1 Channel 2 and Channel 3 Interrupt                          */
    DMA1_Channel4_5_IRQn        = 11,     /*!< DMA1 Channel 4 and Channel 5 Interrupt                          */
    ADC1_IRQn                   = 12,     /*!< ADC1 Interrupt                                                  */
    TIM1_BRK_UP_TRG_COM_IRQn    = 13,     /*!< TIM1 Break, Update, Trigger and Commutation Interrupt           */
    TIM1_CC_IRQn                = 14,     /*!< TIM1 Capture Compare Interrupt                                  */
    TIM3_IRQn                   = 16,     /*!< TIM3 global Interrupt                                           */
    TIM6_IRQn                   = 17,     /*!< TIM6 global Interrupt                                           */
    TIM7_IRQn                   = 18,     /*!< TIM7 global Interrupt                                           */
    TIM14_IRQn                  = 19,     /*!< TIM14 global Interrupt                                          */
    TIM15_IRQn                  = 20,     /*!< TIM15 global Interrupt                                          */
    TIM16_IRQn                  = 21,     /*!< TIM16 global Interrupt                                          */
    TIM17_IRQn                  = 22,     /*!< TIM17 global Interrupt                                          */
    I2C1_IRQn                   = 23,     /*!< I2C1 Event Interrupt & EXTI Line23 Interrupt (I2C1 wakeup)      */
    I2C2_IRQn                   = 24,     /*!< I2C2 Event Interrupt                                            */
    SPI1_IRQn                   = 25,     /*!< SPI1 global Interrupt                                           */
    SPI2_IRQn                   = 26,     /*!< SPI2 global Interrupt                                           */
    USART1_IRQn                 = 27,     /*!< USART1 global Interrupt & EXTI Line25 Interrupt (USART1 wakeup) */
    USART2_IRQn                 = 28,     /*!< USART2 global Interrupt & EXTI Line26 Interrupt (USART2 wakeup) */
    USART3_6_IRQn               = 29,     /*!< USART3 to USART6 global Interrupt                               */
#endif

	/*
	NVIC_DisableIRQ(SysTick_IRQn);
	NVIC_DisableIRQ(TIM1_BRK_UP_TRG_COM_IRQn);
	NVIC_DisableIRQ(TIM1_CC_IRQn);
	NVIC_DisableIRQ(USART1_IRQn);
	NVIC_DisableIRQ(USART2_IRQn);
	*/

    //__disable_irq();

    //SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    /*
    // REMAP VECTOR TABLE:
    #define NVIC_RAM_VECTOR_ADDRESS   (0x20000000)  // Vectors positioned at start of RAM
    #define NVIC_FLASH_VECTOR_ADDRESS (0x08010000)  // Initial vector position in flash
    #define NVIC_NUM_VECTORS      45
    int i;
    uint32_t *old_vectors = (uint32_t *)NVIC_FLASH_VECTOR_ADDRESS;
    for (i = 0; i < NVIC_NUM_VECTORS; i++) {
        *((uint32_t *)(NVIC_RAM_VECTOR_ADDRESS + (i*4))) = old_vectors[i];
    }
    SYSCFG->CFGR1 |= SYSCFG_CFGR1_MEM_MODE; // Embedded SRAM mapped at 0x00000000
    */

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) APPLICATION_ADDRESS);

    /*
     * pokud tu vypnu interrupty
     * nenabehne druha aplikace !!!
     */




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

char buffer[100];


int main(void){
	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* Configure the system clock */
	//SystemClock_Config();

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_USART2_UART_Init();

	GPIO_InitTypeDef  GPIO_InitStruct;

	__GPIOB_CLK_ENABLE();
	GPIO_InitStruct.Pin = GPIO_PIN_5;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_HIGH;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	HAL_Delay(100);
	sprintf(buffer, "Test bootloaderu\n");
	HAL_UART_Transmit(&huart2, (uint8_t*)buffer, strlen(buffer), 200);
	HAL_Delay(100);

	jump();


	while (1){
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
		HAL_Delay(250);
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
		HAL_Delay(250);
		HAL_UART_Transmit(&huart2, (uint8_t*)buffer, strlen(buffer), 200);
	}
}



/* USART1 init function */
static void MX_USART2_UART_Init(void)
{

  huart2.Instance = USART1;		// RS485 = USART2, debug = USART1
  huart2.Init.BaudRate = 115200  ;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }

}



/** Pinout Configuration
*/
static void MX_GPIO_Init(void)
{

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler */
  /* User can add his own implementation to report the HAL error return state */
  while(1) 
  {
  }
  /* USER CODE END Error_Handler */ 
}

#define TIM_MST         TIM1
#define TIM_MST_UP_IRQ  TIM1_BRK_UP_TRG_COM_IRQn
#define TIM_MST_OC_IRQ  TIM1_CC_IRQn
#define TIM_MST_RCC     __TIM1_CLK_ENABLE()

#define TIM_MST_RESET_ON   __TIM1_FORCE_RESET()
#define TIM_MST_RESET_OFF  __TIM1_RELEASE_RESET()

#define HAL_TICK_DELAY (1000) // 1 ms


#ifdef KUS_HOVNA_0
//void us_ticker_irq_handler_internal(struct tc_module* us_tc_module);

void us_ticker_irq_handler_internal(struct tc_module* us_tc_module)
{
	/*
    uint32_t status_flags;

    // Clear TC capture overflow and TC count overflow
    status_flags = TC_STATUS_CAPTURE_OVERFLOW | TC_STATUS_COUNT_OVERFLOW;
    tc_clear_status(&us_ticker_module, status_flags);

    us_ticker_irq_handler();
    */
}
#endif

void set_compare(uint16_t count);

void set_compare(uint16_t count) {
    TimMasterHandle.Instance = TIM_MST;

    // Set new output compare value
    __HAL_TIM_SetCompare(&TimMasterHandle, TIM_CHANNEL_1, count);
    // Enable IT
    __HAL_TIM_ENABLE_IT(&TimMasterHandle, TIM_IT_CC1);
}




volatile uint32_t SlaveCounter;
volatile uint32_t oc_int_part;
volatile uint16_t oc_rem_part;


// Used to increment the slave counter
void TIM1_BRK_UP_TRG_COM_IRQHandler(){

    TimMasterHandle.Instance = TIM_MST;

    // Clear Update interrupt flag
    if (__HAL_TIM_GET_FLAG(&TimMasterHandle, TIM_FLAG_UPDATE) == SET) {
        if (__HAL_TIM_GET_IT_SOURCE(&TimMasterHandle, TIM_IT_UPDATE) == SET) {
            __HAL_TIM_CLEAR_IT(&TimMasterHandle, TIM_IT_UPDATE);
            SlaveCounter++;
        }
    }

}

//#ifdef KUS_HOVNA2
// Used for mbed timeout (channel 1) and HAL tick (channel 2)
void TIM1_CC_IRQHandler(void)
{
    uint16_t cval = TIM_MST->CNT;
    TimMasterHandle.Instance = TIM_MST;



    // Channel 1 for mbed timeout
    if (__HAL_TIM_GET_FLAG(&TimMasterHandle, TIM_FLAG_CC1) == SET) {

        if (__HAL_TIM_GET_IT_SOURCE(&TimMasterHandle, TIM_IT_CC1) == SET) {
            __HAL_TIM_CLEAR_IT(&TimMasterHandle, TIM_IT_CC1);
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_SET);
            if (oc_rem_part > 0) {
                set_compare(oc_rem_part); // Finish the remaining time left
                oc_rem_part = 0;
            } else {
                if (oc_int_part > 0) {
                    set_compare(0xFFFF);
                    oc_rem_part = cval; // To finish the counter loop the next time
                    oc_int_part--;
                } else {
                    //us_ticker_irq_handler();
                }
            }
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET);
        }

    }

    // Channel 2 for HAL tick
    if (__HAL_TIM_GET_FLAG(&TimMasterHandle, TIM_FLAG_CC2) == SET) {

        if (__HAL_TIM_GET_IT_SOURCE(&TimMasterHandle, TIM_IT_CC2) == SET) {
            __HAL_TIM_CLEAR_IT(&TimMasterHandle, TIM_IT_CC2);
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_SET);
            uint32_t val = __HAL_TIM_GetCounter(&TimMasterHandle);
            if ((val - PreviousVal) >= HAL_TICK_DELAY) {
                // Increment HAL variable
                HAL_IncTick();
                // Prepare next interrupt
                __HAL_TIM_SetCompare(&TimMasterHandle, TIM_CHANNEL_2, val + HAL_TICK_DELAY);
                PreviousVal = val;
            }
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET);
        }

    }


}
//#endif

// Reconfigure the HAL tick using a standard timer instead of systick.
HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority) {

	GPIO_InitTypeDef  GPIO_InitStruct;

	__GPIOA_CLK_ENABLE();
	GPIO_InitStruct.Pin = GPIO_PIN_11 | GPIO_PIN_12;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_HIGH;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET);

    // Enable timer clock
    TIM_MST_RCC;

    // Reset timer
    TIM_MST_RESET_ON;
    TIM_MST_RESET_OFF;

    // Update the SystemCoreClock variable
    SystemCoreClockUpdate();

    // Configure time base
    TimMasterHandle.Instance = TIM_MST;
    TimMasterHandle.Init.Period        = 0xFFFF;
    TimMasterHandle.Init.Prescaler     = (uint32_t)(SystemCoreClock / 1000000) - 1; // 1 us tick
    TimMasterHandle.Init.ClockDivision = 0;
    TimMasterHandle.Init.CounterMode   = TIM_COUNTERMODE_UP;
    HAL_TIM_Base_Init(&TimMasterHandle);

    // Configure output compare channel 1 for mbed timeout (enabled later when used)
    HAL_TIM_OC_Start(&TimMasterHandle, TIM_CHANNEL_1);

    // Configure output compare channel 2 for HAL tick
    HAL_TIM_OC_Start(&TimMasterHandle, TIM_CHANNEL_2);
    PreviousVal = __HAL_TIM_GetCounter(&TimMasterHandle);
    __HAL_TIM_SetCompare(&TimMasterHandle, TIM_CHANNEL_2, PreviousVal + HAL_TICK_DELAY);

    // Configure interrupts
    // Update interrupt used for 32-bit counter
    // Output compare channel 1 interrupt for mbed timeout
    // Output compare channel 2 interrupt for HAL tick
    //NVIC_SetVector(TIM_MST_UP_IRQ, (uint32_t)timer_update_irq_handler);
    NVIC_EnableIRQ(TIM_MST_UP_IRQ);
    NVIC_SetPriority(TIM_MST_UP_IRQ, 0);
    //NVIC_SetVector(TIM_MST_OC_IRQ, (uint32_t)timer_oc_irq_handler);
    NVIC_EnableIRQ(TIM_MST_OC_IRQ);
    NVIC_SetPriority(TIM_MST_OC_IRQ, 1);

    // Enable interrupts
    __HAL_TIM_ENABLE_IT(&TimMasterHandle, TIM_IT_UPDATE); // For 32-bit counter
    __HAL_TIM_ENABLE_IT(&TimMasterHandle, TIM_IT_CC2); // For HAL tick

    // Enable timer
    HAL_TIM_Base_Start(&TimMasterHandle);

    return HAL_OK;
}

void HAL_SuspendTick(void)
{
    TimMasterHandle.Instance = TIM_MST;

    // Disable HAL tick and us_ticker update interrupts (used for 32 bit counter)
    __HAL_TIM_DISABLE_IT(&TimMasterHandle, (TIM_IT_CC2 | TIM_IT_UPDATE));
}

void HAL_ResumeTick(void)
{
    TimMasterHandle.Instance = TIM_MST;

	// Enable HAL tick and us_ticker update interrupts (used for 32 bit counter)
	__HAL_TIM_ENABLE_IT(&TimMasterHandle, (TIM_IT_CC2 | TIM_IT_UPDATE));
}

/**
  * @}
  */ 

/**
  * @}
*/ 

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
