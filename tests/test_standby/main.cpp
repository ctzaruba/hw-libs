#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX);
//USBSerial	usb(0x1f00, 0x2012, 0x0001, false);

void StandbyMode_Measure(void);
void ETH_PhyEnterPowerDownMode(void);

void init(){

	pc.baud(115200);

	pc.printf("CPU started\n");

	Thread::wait(10000);

	pc.printf("Going to STANDBY\n");
	Thread::wait(20);

	ETH_PhyEnterPowerDownMode();
	Thread::wait(20);

	StandbyMode_Measure();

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


