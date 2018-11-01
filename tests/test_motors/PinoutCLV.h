/*
 * PinoutCLV.h
 *
 *  Created on: 1. 11. 2018
 *      Author: Viktor
 */

#ifndef PINOUTCLV_H_
#define PINOUTCLV_H_

// List of all supported hardware revisions.
#define	CLV_180711			1
#define	CLV_181018			2

// Select used hardware revision.
#define CLV_HW_REVISION		CLV_181018


// Pinout definition for each version
#if CLV_HW_REVISION == CLV_180711
	#define CLV_RM_ONOFF 			NC
	#define CLV_RM_DOWN 			Y12
	#define CLV_RM_UP 				Y11
	#define CLV_RM_MAN 				Y14
	#define CLV_RM_CONN 			NC
	#define CLV_RM_XX 				Y13

	#define CLV_MCU_M_PWM_1 		Y06
	#define CLV_MCU_M_DIR_1 		Y22
	#define CLV_MCU_M_PWR_1 		Y23
	#define CLV_MCU_M_ERR_1 		Y18

	#define CLV_MCU_M_PWM_2 		Y08
	#define CLV_MCU_M_DIR_2 		Y21
	#define CLV_MCU_M_PWR_2 		Y20
	#define CLV_MCU_M_ERR_2 		Y19

	#define CLV_EM1300_PIN_TX		Y10
	#define CLV_EM1300_PIN_RX		Y09

	#define CLV_REED_PIN			Y04

	#define CLV_BACKLIGHT_PIN_RELAY	Y24
	#define CLV_BACKLIGHT_PIN_SENSE	Y25

	#define CLV_PIEZO_PIN			Y26

	#define CLV_RFID_PIN_SDA		Y20
	#define CLV_RFID_PIN_SCL		Y21

#elif CLV_HW_REVISION == CLV_181018
	#define CLV_RM_ONOFF 			Y19
	#define CLV_RM_DOWN 			Y18
	#define CLV_RM_UP 				Y17
	#define CLV_RM_MAN 				Y16
	#define CLV_RM_CONN 			Y15
	#define CLV_RM_XX 				Y22

	#define CLV_MCU_M_PWM_1			Y06
	#define CLV_MCU_M_DIR_1			Y03
	#define CLV_MCU_M_PWR_1			Y04
	#define CLV_MCU_M_ERR_1			Y05

	#define CLV_MCU_M_PWM_2			Y08
	#define CLV_MCU_M_DIR_2			Y12
	#define CLV_MCU_M_PWR_2			Y13
	#define CLV_MCU_M_ERR_2			Y14

	#define CLV_EM1300_PIN_TX		Y10
	#define CLV_EM1300_PIN_RX		Y09

	#define CLV_REED_PIN			Y23

	#define CLV_BACKLIGHT_PIN_RELAY	Y24
	#define CLV_BACKLIGHT_PIN_SENSE	Y25

	#define CLV_PIEZO_PIN			Y26

	#define CLV_IBUTTON_PIN_IN		Y03
	#define CLV_IBUTTON_PIN_OUT		Y02
	#define CLV_IBUTTON_PIN_GREEN	NC
	#define CLV_IBUTTON_PIN_RED		NC
#else
	#error "Missing CLV hardware revision definition."
#endif



#endif /* PINOUTCLV_H_ */
