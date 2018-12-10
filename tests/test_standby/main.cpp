#include "byzance.h"
//#include "eth_arch.h"
#include "WakeUp.h"

Serial		pc(SERIAL_TX, SERIAL_RX);
//USBSerial	usb(0x1f00, 0x2012, 0x0001, false);

void StandbyMode_Measure(void);
void ETH_PhyEnterPowerDownMode(void);
void ETH_PhyEnterPowerUpMode(void);
void StopMode_Measure(void);

#include "stm32f4xx_hal_flash.h"
#include "stm32f4xx_hal_flash_ex.h"

void pre_init(){
	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

bool waken_by_interrupt = false;


// toto je ISR - nesmí se tu nic dalšího volat
// může se tu jenom nastavit flag a zpracuje se to v jiném kontextu
void wake_interrupt(){

	waken_by_interrupt = true;

}

Timer t;

void init(){

	pc.baud(115200);

	pc.printf("CPU started\n");

	t.start();

	__HAL_RCC_PWR_CLK_ENABLE();

		// Allow access to Backup
		// bez tohoto nefunguje wakeup knihovna
	  HAL_PWR_EnableBkUpAccess();

	  /* Reset RTC Domain */
	  __HAL_RCC_BACKUPRESET_FORCE();
	  __HAL_RCC_BACKUPRESET_RELEASE();

	ThisThread::sleep_for(5000);

	pc.printf("Going to mbed sleep; t = %d\n", t.read_ms());
	//WakeUp::set_ms(5000);

	//sleep();

	//sleep_manager_sleep_auto();

	ETH_PhyEnterPowerDownMode();

	WakeUp::attach(&wake_interrupt);

	WakeUp::set_ms(5000);

	//hal_sleep();


	  // Disable all used wakeup sources: Pin1(PA.0)
	  HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1);

	  // Clear all related wakeup flags
	  __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);

	  __HAL_RCC_GPIOA_CLK_ENABLE();

	  GPIO_InitTypeDef GPIO_InitStruct;
	  GPIO_InitStruct.Pin = GPIO_PIN_0;
	  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	  GPIO_InitStruct.Speed = GPIO_SPEED_FAST;
	  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	  // Re-enable all used wakeup sources: Pin1(PA.0)
	  HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);

	hal_deepsleep();

	//ThisThread::sleep_for(15000);

	//StandbyMode_Measure();
	//StopMode_Measure();

	pc.printf("Waken up, t = %d\n", t.read_ms());

	//sleep_manager_unlock_deep_sleep();

	//ETH_PhyEnterPowerUpMode();

	//Byzance::get_itf()->get_stack();

}

void loop(){

	if(waken_by_interrupt){

		pc.printf("wake interrupt\n");

		// Feed the dog
		Watchdog::instance()->service();

		/*
		__HAL_RCC_PWR_CLK_ENABLE();

			// Allow access to Backup
			// bez tohoto nefunguje wakeup knihovna
		  HAL_PWR_EnableBkUpAccess();

		  // Reset RTC Domain
		  __HAL_RCC_BACKUPRESET_FORCE();
		  __HAL_RCC_BACKUPRESET_RELEASE();

		HAL_PWR_EnableBkUpAccess();

		WakeUp::attach(&wake_interrupt);
		*/

		WakeUp::set_ms(5000);

		waken_by_interrupt = false;

		hal_deepsleep();

	}

	pc.printf("Running, t = %d\n", t.read_ms());
	ThisThread::sleep_for(1000);

}

/**
  * @brief  This function configures the system to enter Standby mode for
  *         current consumption measurement purpose.
  *         STANDBY Mode
  *         ============
  *           - Backup SRAM and RTC OFF
  *           - IWDG and LSI OFF
  *           - Wakeup using WakeUp Pin (PA.00)
  * @param  None
  * @retval None
  */
void StandbyMode_Measure(void)
{
  /* Enable Power Clock */
  __HAL_RCC_PWR_CLK_ENABLE();

  /* Allow access to Backup */
  HAL_PWR_EnableBkUpAccess();

  /* Reset RTC Domain */
  __HAL_RCC_BACKUPRESET_FORCE();
  __HAL_RCC_BACKUPRESET_RELEASE();

  /* Disable all used wakeup sources: Pin1(PA.0) */
  HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1);

  /* Clear all related wakeup flags */
  __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);

  /* Re-enable all used wakeup sources: Pin1(PA.0) */
  HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);

  /*## Enter Standby Mode ####################################################*/
  /* Request to enter STANDBY mode  */
  HAL_PWR_EnterSTANDBYMode();
}

/**
  * @brief  This function configures the system to enter Stop mode with RTC
  *         clocked by LSE or LSI for current consumption measurement purpose.
  *         STOP Mode with RTC clocked by LSE/LSI
  *         =====================================
  *           - RTC Clocked by LSE or LSI
  *           - Regulator in LP mode
  *           - Under drive feature enabled
  *           - HSI, HSE OFF and LSI OFF if not used as RTC Clock source
  *           - No IWDG
  *           - FLASH in deep power down mode
  *           - Automatic Wakeup using RTC clocked by LSE/LSI (~20s)
  * @param  None
  * @retval None
  */
void StopMode_Measure(void)
{

	  __HAL_RCC_GPIOA_CLK_ENABLE();

	  GPIO_InitTypeDef GPIO_InitStruct;
	  GPIO_InitStruct.Pin = GPIO_PIN_0;
	  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
	  GPIO_InitStruct.Speed = GPIO_SPEED_FAST;
	  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	  /* Disable all used wakeup sources: Pin1(PA.0) */
	  HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1);

	  /* Clear all related wakeup flags */
	  __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);

	  /* Re-enable all used wakeup sources: Pin1(PA.0) */
	  HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);

	  RTC_HandleTypeDef RTCHandle;

	  /* Configure RTC prescaler and RTC data registers as follows:
	  - Hour Format = Format 24
	  - Asynch Prediv = Value according to source clock
	  - Synch Prediv = Value according to source clock
	  - OutPut = Output Disable
	  - OutPutPolarity = High Polarity
	  - OutPutType = Open Drain */
	  RTCHandle.Instance = RTC;
	  RTCHandle.Init.HourFormat = RTC_HOURFORMAT_24;
	  RTCHandle.Init.AsynchPrediv = 0x7F;
	  RTCHandle.Init.SynchPrediv = 0x00FF;
	  RTCHandle.Init.OutPut = RTC_OUTPUT_DISABLE;
	  RTCHandle.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
	  RTCHandle.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;

	  if(HAL_RTC_Init(&RTCHandle) != HAL_OK)
	  {
	    /* Initialization Error */
	    //Error_Handler();

	  }

	  /*## Configure the Wake up timer ###########################################*/
	  /*  RTC Wakeup Interrupt Generation:
	      Wakeup Time Base = (RTC_WAKEUPCLOCK_RTCCLK_DIV /(LSI))
	      Wakeup Time = Wakeup Time Base * WakeUpCounter
	                  = (RTC_WAKEUPCLOCK_RTCCLK_DIV /(LSI)) * WakeUpCounter
	      ==> WakeUpCounter = Wakeup Time / Wakeup Time Base

	      To configure the wake up timer to 20s the WakeUpCounter is set to 0xA017:
	        RTC_WAKEUPCLOCK_RTCCLK_DIV = RTCCLK_Div16 = 16
	        Wakeup Time Base = 16 /(~32.768KHz) = ~0,488 ms
	        Wakeup Time = ~20s = 0,488ms  * WakeUpCounter
	        ==> WakeUpCounter = ~20s/0,488ms = 40983 = 0xA017 */

	  /* Disable Wake-up timer */
	  HAL_RTCEx_DeactivateWakeUpTimer(&RTCHandle);

  /* FLASH Deep Power Down Mode enabled */
  HAL_PWREx_EnableFlashPowerDown();

  /*## Enter under-drive Stop Mode ###########################################*/
  //HAL_PWREx_EnterUnderDriveSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
  HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);

  /* Configures system clock after wake-up from STOP: enable HSI, PLL and select
     PLL as system clock source (HSI and PLL are disabled in STOP mode) */
  //SYSCLKConfig_STOP();

  /* Exit Ethernet Phy from low power mode */
 // ETH_PhyExitFromPowerDownMode();

  SetSysClock();

  /* Re-enable all used wakeup sources: Pin1(PA.0) */
  //HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);

}

/**
  * @brief  This function configures the ETH PHY to enter the power down mode
  *         This function should be called before entering the low power mode.
  * @param  None
  * @retval None
  */
void ETH_PhyEnterPowerDownMode(void)
{

#define INIT_LL

#ifdef INIT_LL
	GPIO_InitTypeDef GPIO_InitStructure;

	/*
	* ALREADY DONE FROM stm32f4_eth_init
	*/
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();

	/**ETH GPIO Configuration
	   PC1     ------> ETH_MDC
	   PA1     ------> ETH_REF_CLK
	   PA2     ------> ETH_MDIO
	   PA7     ------> ETH_CRS_DV
	   PC4     ------> ETH_RXD0
	   PC5     ------> ETH_RXD1
	   PB11     ------> ETH_TX_EN
	   PB12     ------> ETH_TXD0
	   PB13     ------> ETH_TXD1
	 */

	GPIO_InitStructure.Speed = GPIO_SPEED_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	GPIO_InitStructure.Pin = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStructure);

	GPIO_InitStructure.Pin = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.Pin = GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStructure);

	/* Enable the Ethernet global Interrupt */
	HAL_NVIC_SetPriority(ETH_IRQn, 0x7, 0);
	HAL_NVIC_EnableIRQ(ETH_IRQn);

	/* Enable ETHERNET clock */
	__HAL_RCC_ETH_CLK_ENABLE();
#endif

  ETH_HandleTypeDef heth;
  uint32_t phyregval = 0;

  /* Set ETH Handle parameters */
  heth.Instance = ETH;
  heth.Init.PhyAddress = 0x00;

  /* Configure MDC clock: the MDC Clock Range configuration
	   depends on the system clock: 180Mhz/102 = 1.76MHz  */
  /* MDC: a periodic clock that provides the timing reference for
	   the MDIO data transfer which shouldn't exceed the maximum frequency of 2.5 MHz.*/
  //heth.Instance->MACMIIAR = (uint32_t)ETH_MACMIIAR_CR_Div102;

  /*****************************************************************/

  /* ETH PHY configuration in Power Down mode **********************/

  /* Read ETH PHY control register */

  HAL_StatusTypeDef rc;

  rc = HAL_ETH_ReadPHYRegister(&heth, PHY_BCR, &phyregval);
  pc.printf("rc = %d\n", rc);

  /* Set Power down mode bit */
  pc.printf("regval = %X\n", phyregval);
  phyregval |= PHY_POWERDOWN;
  pc.printf("regval = %X\n", phyregval);

  /* Write new value to ETH PHY control register */
  rc = HAL_ETH_WritePHYRegister(&heth, PHY_BCR, phyregval);
  pc.printf("rc = %d\n", rc);

  /*****************************************************************/

  /* Disable periph CLKs */
	__HAL_RCC_GPIOA_CLK_DISABLE();
	__HAL_RCC_GPIOB_CLK_DISABLE();
	__HAL_RCC_GPIOC_CLK_DISABLE();
	__HAL_RCC_ETH_CLK_DISABLE();

}

/**
  * @brief  This function configures the ETH PHY to enter the power down mode
  *         This function should be called before entering the low power mode.
  * @param  None
  * @retval None
  */
void ETH_PhyEnterPowerUpMode(void)
{

#define INIT_LL

#ifdef INIT_LL
	GPIO_InitTypeDef GPIO_InitStructure;

	/*
	* ALREADY DONE FROM stm32f4_eth_init
	*/
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();

	/**ETH GPIO Configuration
	   PC1     ------> ETH_MDC
	   PA1     ------> ETH_REF_CLK
	   PA2     ------> ETH_MDIO
	   PA7     ------> ETH_CRS_DV
	   PC4     ------> ETH_RXD0
	   PC5     ------> ETH_RXD1
	   PB11     ------> ETH_TX_EN
	   PB12     ------> ETH_TXD0
	   PB13     ------> ETH_TXD1
	 */

	GPIO_InitStructure.Speed = GPIO_SPEED_HIGH;
	GPIO_InitStructure.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStructure.Pull = GPIO_NOPULL;
	GPIO_InitStructure.Alternate = GPIO_AF11_ETH;
	GPIO_InitStructure.Pin = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStructure);

	GPIO_InitStructure.Pin = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.Pin = GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStructure);

	/* Enable the Ethernet global Interrupt */
	HAL_NVIC_SetPriority(ETH_IRQn, 0x7, 0);
	HAL_NVIC_EnableIRQ(ETH_IRQn);

	/* Enable ETHERNET clock */
	__HAL_RCC_ETH_CLK_ENABLE();
#endif

  ETH_HandleTypeDef heth;
  uint32_t phyregval = 0;

  /* Set ETH Handle parameters */
  heth.Instance = ETH;
  heth.Init.PhyAddress = 0x00;

  /* Configure MDC clock: the MDC Clock Range configuration
	   depends on the system clock: 180Mhz/102 = 1.76MHz  */
  /* MDC: a periodic clock that provides the timing reference for
	   the MDIO data transfer which shouldn't exceed the maximum frequency of 2.5 MHz.*/
  //heth.Instance->MACMIIAR = (uint32_t)ETH_MACMIIAR_CR_Div102;

  /*****************************************************************/

  /* ETH PHY configuration in Power Down mode **********************/

  /* Read ETH PHY control register */

  HAL_StatusTypeDef rc;

  rc = HAL_ETH_ReadPHYRegister(&heth, PHY_BCR, &phyregval);
  pc.printf("rc = %d\n", rc);

  /* Reset Power down mode bit */
  pc.printf("regval = %X\n", phyregval);
  phyregval &= ~PHY_POWERDOWN;
  pc.printf("regval = %X\n", phyregval);

  /* Write new value to ETH PHY control register */
  rc = HAL_ETH_WritePHYRegister(&heth, PHY_BCR, phyregval);
  pc.printf("rc = %d\n", rc);


}

#if HOVNA
void Wakeup(void)
{

	RTC_HandleTypeDef RTCHandle;

  RTCHandle.Instance = RTC;

  /* Configure RTC prescaler and RTC data registers as follow:
      - Hour Format = Format 24
      - Asynch Prediv = Value according to source clock
      - Synch Prediv = Value according to source clock
      - OutPut = Output Disable
      - OutPutPolarity = High Polarity
      - OutPutType = Open Drain */
  RTCHandle.Init.HourFormat = RTC_HOURFORMAT_24;
  RTCHandle.Init.AsynchPrediv = RTC_ASYNCH_PREDIV;
  RTCHandle.Init.SynchPrediv = RTC_SYNCH_PREDIV;
  RTCHandle.Init.OutPut = RTC_OUTPUT_DISABLE;
  RTCHandle.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  RTCHandle.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;

  if(HAL_RTC_Init(&RTCHandle) != HAL_OK)
  {
    /* Initialization Error */
    Error_Handler();
  }

  /*## Configure the Wake up timer ###########################################*/
  /*  RTC Wakeup Interrupt Generation:
      Wakeup Time Base = (RTC_WAKEUPCLOCK_RTCCLK_DIV /(LSI))
      Wakeup Time = Wakeup Time Base * WakeUpCounter
                  = (RTC_WAKEUPCLOCK_RTCCLK_DIV /(LSI)) * WakeUpCounter
      ==> WakeUpCounter = Wakeup Time / Wakeup Time Base

      To configure the wake up timer to 20s the WakeUpCounter is set to 0xA017:
        RTC_WAKEUPCLOCK_RTCCLK_DIV = RTCCLK_Div16 = 16
        Wakeup Time Base = 16 /(~32.768KHz) = ~0,488 ms
        Wakeup Time = ~20s = 0,488ms  * WakeUpCounter
        ==> WakeUpCounter = ~20s/0,488ms = 40983 = 0xA017 */
  HAL_RTCEx_SetWakeUpTimer_IT(&RTCHandle, 0xA017, RTC_WAKEUPCLOCK_RTCCLK_DIV16);

  /* FLASH Deep Power Down Mode enabled */
  HAL_PWREx_EnableFlashPowerDown();

  /* Enter under-drive Stop Mode */
  HAL_PWREx_EnterUnderDriveSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);

  /* Configures system clock after wake-up from STOP: enable HSE, PLL and select
     PLL as system clock source (HSE and PLL are disabled in STOP mode) */
  SYSCLKConfig_STOP();

  /* Disable Wake-up timer */
  if(HAL_RTCEx_DeactivateWakeUpTimer(&RTCHandle) != HAL_OK)
  {
    /* Initialization Error */
    //Error_Handler();
  }
}

/**
  * @brief  Configures system clock after wake-up from STOP: enable HSE, PLL
  *         and select PLL as system clock source.
  * @param  None
  * @retval None
  */
static void SYSCLKConfig_STOP(void)
{
  RCC_ClkInitTypeDef RCC_ClkInitStruct;
  RCC_OscInitTypeDef RCC_OscInitStruct;
  uint32_t pFLatency = 0;

  /* Get the Oscillators configuration according to the internal RCC registers */
  HAL_RCC_GetOscConfig(&RCC_OscInitStruct);

  /* After wake-up from STOP reconfigure the system clock: Enable HSE and PLL */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    //Error_Handler();
  }

  /* Get the Clocks configuration according to the internal RCC registers */
  HAL_RCC_GetClockConfig(&RCC_ClkInitStruct, &pFLatency);

  /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2
     clocks dividers */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  if(HAL_RCC_ClockConfig(&RCC_ClkInitStruct, pFLatency) != HAL_OK)
  {
    //Error_Handler();
  }
}

#endif

