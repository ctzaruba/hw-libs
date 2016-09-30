/*
 ******************************************************************************
 * @file    deviceG2_leds.h
 * @author  Ing. Martin Borýsek
 * @version V1.0.0
 * @date    30. 09. 2016
 * @brief   This file handles LEDS on WRLSKITG2 and BUSKITG2 kit.
 ******************************************************************************/

#include "deviceG2_leds.h"

GPIO_TypeDef* LED_PORT[LEDn] = {
	GREEN_GPIO_PORT,
	RED_GPIO_PORT,
	SYS_GPIO_PORT
};

const uint16_t LED_PIN[LEDn] = {
	GREEN_PIN,
    RED_PIN,
    SYS_PIN
};

/**
  * @brief  Configures LED GPIO.
  * @param  Led: LED to be configured. 
  *          This parameter can be one of the following values:
  *            @arg  GREEN
  *            @arg  RED
  *            @arg  SYS
  * @retval None
  */

void BSP_LED_Init(Led_TypeDef Led) {
	GPIO_InitTypeDef  GPIO_InitStruct;

	LEDx_GPIO_CLK_ENABLE(Led);
	GPIO_InitStruct.Pin = LED_PIN[Led];
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	GPIO_InitStruct.Speed = GPIO_SPEED_HIGH;
	HAL_GPIO_Init(LED_PORT[Led], &GPIO_InitStruct);
	HAL_GPIO_WritePin(LED_PORT[Led], LED_PIN[Led], GPIO_PIN_RESET);
}

/**
  * @brief  Turns selected LED On.
  * @param  Led: LED to be set on 
  *          This parameter can be one of the following values:
  *            @arg  GREEN
  *            @arg  RED
  *            @arg  SYS
  * @retval None
  */
void BSP_LED_On(Led_TypeDef Led) {
	HAL_GPIO_WritePin(LED_PORT[Led], LED_PIN[Led], GPIO_PIN_SET);
}

/**
  * @brief  Turns selected LED Off. 
  * @param  Led: LED to be set off
  *          This parameter can be one of the following values:
  *            @arg  GREEN
  *            @arg  RED
  *            @arg  SYS
  * @retval None
  */
void BSP_LED_Off(Led_TypeDef Led) {
	HAL_GPIO_WritePin(LED_PORT[Led], LED_PIN[Led], GPIO_PIN_RESET);
}

/**
  * @brief  Toggles the selected LED.
  * @param  Led: LED to be toggled
  *          This parameter can be one of the following values:
  *            @arg  GREEN
  *            @arg  RED
  *            @arg  SYS
  * @retval None
  */
void BSP_LED_Toggle(Led_TypeDef Led) {
  HAL_GPIO_TogglePin(LED_PORT[Led], LED_PIN[Led]);
}
