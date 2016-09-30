/******************************************************************************
 * @file    deviceG2_btn.h
 * @author  Ing. Martin Bor�sek
 * @version V1.0.0
 * @date    30. 09. 2016
 * @brief   This file includes Board Support Package (BSP) driver for button.
 ******************************************************************************/

#include "deviceG2_btn.h"

GPIO_TypeDef* BUTTON_PORT[BUTTONn] = {USR_BUTTON_GPIO_PORT};

const uint16_t BUTTON_PIN[BUTTONn] = {USR_BUTTON_PIN};

/**
  * @brief  Configures button GPIO and EXTI Line.
  * @param  Button: Button to be configured
  *          This parameter can be one of the following values:
  *            @arg  BUTTON_USR
  * @retval None
  */

void BSP_PB_Init(Button_TypeDef Button)
{
	GPIO_InitTypeDef GPIO_InitStruct;

	// Enable the BUTTON clock
	BUTTONx_GPIO_CLK_ENABLE(Button);

	// Configure Button pin as input
	GPIO_InitStruct.Pin = BUTTON_PIN[Button];
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_HIGH;
	HAL_GPIO_Init(BUTTON_PORT[Button], &GPIO_InitStruct);
}


/**
  * @brief  Returns the selected button state.
  * @param  Button: Button to be checked
  *          This parameter can be one of the following values:
  *            @arg  BUTTON_USR
  * @retval The Button GPIO pin value
  */
uint32_t BSP_PB_GetState(Button_TypeDef Button)
{
	return HAL_GPIO_ReadPin(BUTTON_PORT[Button], BUTTON_PIN[Button]);
}                         
