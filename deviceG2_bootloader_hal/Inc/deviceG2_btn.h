/******************************************************************************
 * @file    deviceG2_btn.h
 * @author  Ing. Martin Bor�sek
 * @version V1.0.0
 * @date    30. 09. 2016
 * @brief   This file includes Board Support Package (BSP) driver for button.
 ******************************************************************************/

#ifndef __DEVICEG2_BTN_H
#define __DEVICEG2_BTN_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

typedef enum
{  
  BUTTON_USR = 0,
}Button_TypeDef;

typedef enum 
{  
  BUTTON_MODE_GPIO = 0,
  BUTTON_MODE_EXTI = 1
}ButtonMode_TypeDef;

typedef enum 
{
  RS485 = 0,
  FTDI = 1
}COM_TypeDef;

#define BUTTONn                             1

#define USR_BUTTON_PIN                   GPIO_PIN_0
#define USR_BUTTON_GPIO_PORT             GPIOA
#define USR_BUTTON_GPIO_CLK_ENABLE()     __GPIOA_CLK_ENABLE()
#define USR_BUTTON_GPIO_CLK_DISABLE()    __GPIOA_CLK_DISABLE()
#define USR_BUTTON_EXTI_IRQn             EXTI0_IRQn

#define BUTTONx_GPIO_CLK_ENABLE(__INDEX__)  do{if((__INDEX__) == 0) USR_BUTTON_GPIO_CLK_ENABLE();\
										  } while(0);

#define BUTTONx_GPIO_CLK_DISABLE(__INDEX__)  do{if((__INDEX__) == 0) USR_BUTTON_GPIO_CLK_DISABLE();\
										  } while(0);

void             BSP_PB_Init(Button_TypeDef Button);
uint32_t         BSP_PB_GetState(Button_TypeDef Button);

#ifdef __cplusplus
}
#endif

#endif /* __DEVICEG2_BTN_H */
