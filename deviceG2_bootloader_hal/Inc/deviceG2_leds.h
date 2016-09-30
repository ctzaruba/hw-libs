/*
 ******************************************************************************
 * @file    deviceG2_leds.h
 * @author  Ing. Martin Borýsek
 * @version V1.0.0
 * @date    30. 09. 2016
 * @brief   This file handles LEDS on WRLSKITG2 and BUSKITG2 kit.
 ******************************************************************************/

#ifndef __DEVICEG2_LEDS_H
#define __DEVICEG2_LEDS_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "stm32f0xx_hal.h"
   
typedef enum {
	GREEN = 0,
	RED = 1,
	SYS = 2
}Led_TypeDef;

// LEDKY
#define LEDn						3

#define GREEN_PIN					GPIO_PIN_15
#define GREEN_GPIO_PORT				GPIOA
#define GREEN_GPIO_CLK_ENABLE()		__GPIOA_CLK_ENABLE()
#define GREEN_GPIO_CLK_DISABLE()	__GPIOA_CLK_DISABLE()
    
#define RED_PIN						GPIO_PIN_6
#define RED_GPIO_PORT				GPIOB
#define RED_GPIO_CLK_ENABLE()		__GPIOB_CLK_ENABLE()
#define RED_GPIO_CLK_DISABLE()		__GPIOB_CLK_DISABLE()
  
#define SYS_PIN						GPIO_PIN_5
#define SYS_GPIO_PORT				GPIOB
#define SYS_GPIO_CLK_ENABLE()		__GPIOB_CLK_ENABLE()
#define SYS_GPIO_CLK_DISABLE()		__GPIOB_CLK_DISABLE()

#define LEDx_GPIO_CLK_ENABLE(__INDEX__) do{ \
	if((__INDEX__) == 0) GREEN_GPIO_CLK_ENABLE(); else \
    if((__INDEX__) == 1) RED_GPIO_CLK_ENABLE(); else \
    if((__INDEX__) == 2) SYS_GPIO_CLK_ENABLE();\
} while(0);

#define LEDx_GPIO_CLK_DISABLE(__INDEX__) do{ \
	if((__INDEX__) == 0) GREEN_GPIO_CLK_DISABLE(); else \
    if((__INDEX__) == 1) RED_GPIO_CLK_DISABLE(); else \
    if((__INDEX__) == 2) SYS_GPIO_CLK_DISABLE();\
} while(0);

void BSP_LED_Init(Led_TypeDef Led);
void BSP_LED_On(Led_TypeDef Led);
void BSP_LED_Off(Led_TypeDef Led);
void BSP_LED_Toggle(Led_TypeDef Led);

#ifdef __cplusplus
}
#endif

#endif /* __DEVICEG2_LEDS_H */
