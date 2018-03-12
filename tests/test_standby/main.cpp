#include "byzance.h"
#include "eth_arch.h"

Serial		pc(SERIAL_TX, SERIAL_RX);
//USBSerial	usb(0x1f00, 0x2012, 0x0001, false);

void StandbyMode_Measure(void);
void ETH_PhyEnterPowerDownMode(void);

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

void init(){

	pc.baud(115200);

	pc.printf("CPU started\n");

	/** @brief  Check PWR flag is set or not.
	  * @param  __FLAG__: specifies the flag to check.
	  *           This parameter can be one of the following values:
	  *            @arg PWR_FLAG_WU: Wake Up flag. This flag indicates that a wakeup event
	  *                  was received from the WKUP pin or from the RTC alarm (Alarm A
	  *                  or Alarm B), RTC Tamper event, RTC TimeStamp event or RTC Wakeup.
	  *                  An additional wakeup event is detected if the WKUP pin is enabled
	  *                  (by setting the EWUP bit) when the WKUP pin level is already high.
	  *            @arg PWR_FLAG_SB: StandBy flag. This flag indicates that the system was
	  *                  resumed from StandBy mode.
	  *            @arg PWR_FLAG_PVDO: PVD Output. This flag is valid only if PVD is enabled
	  *                  by the HAL_PWR_EnablePVD() function. The PVD is stopped by Standby mode
	  *                  For this reason, this bit is equal to 0 after Standby or reset
	  *                  until the PVDE bit is set.
	  *            @arg PWR_FLAG_BRR: Backup regulator ready flag. This bit is not reset
	  *                  when the device wakes up from Standby mode or by a system reset
	  *                  or power reset.
	  *            @arg PWR_FLAG_VOSRDY: This flag indicates that the Regulator voltage
	  *                 scaling output selection is ready.
	  * @retval The new state of __FLAG__ (TRUE or FALSE).
	  */

	if(__HAL_PWR_GET_FLAG(PWR_FLAG_WU)){
		pc.printf("PWR_FLAG_WU\n");
	} else {
		pc.printf("PWR_FLAG_WU (MISSING)\n");
	}

	if(__HAL_PWR_GET_FLAG(PWR_FLAG_SB)){
		pc.printf("PWR_FLAG_SB\n");
		__HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);
		pc.printf("PWR_FLAG_SB cleared\n");
	} else {
		pc.printf("PWR_FLAG_SB (MISSING)\n");
	}

	Thread::wait(10000);

	pc.printf("Going to STANDBY\n");
	Thread::wait(20);

	//rtc_set_wake_up_timer(1000);

	ETH_PhyEnterPowerDownMode();
	Thread::wait(20);

	__HAL_DBGMCU_FREEZE_IWDG();

	StandbyMode_Measure();

	//Byzance::get_itf()->get_stack();

}

void loop(){
	pc.printf("Running...\n");
	Thread::wait(1000);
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
