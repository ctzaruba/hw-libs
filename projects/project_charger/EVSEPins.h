/*
 * EVSEPins.h
 *
 *  Created on: 21. 1. 2019
 *      Author: martin
 */

#ifndef EVSEPINS_H_
#define EVSEPINS_H_

#define CHARGER_181001 0
#define CHARGER_181201 1

#define CHARGER_REVISION CHARGER_181201

#if CHARGER_REVISION == CHARGER_181001

#define M_EM_DIR 	Y11
#define M_EM_TXD 	Y10
#define M_EM_EXD 	Y09

#define M_CP_PWM 	Y08

#define M_MOTOR_IN1 Y07
#define M_MOTOR_IN2 Y06
#define M_LOCK 		Y05

#define GFCI_OUT 	Y02
#define M_RELAY_OUT Y19

#define M_ADC_CS 	Y18
#define M_SPI_MISO 	Y17
#define M_SPI_MOSI 	Y16
#define M_SPI_CLK 	Y15

#elif CHARGER_REVISION == CHARGER_181201

//buttons
#define M_BUT1_DET	Y14
#define M_BUT1_BL	Y13
#define M_BUT2_DET	Y25
#define M_BUT2_BL	Y26

//electrometer RS-485
#define M_EM_DIR 	Y11
#define M_EM_TXD 	Y10
#define M_EM_EXD 	Y09

//Control Pilot PWM
#define M_CP_PWM 	Y08

//motor control and lonck detection
#define M_MOTOR_IN1 Y07
#define M_MOTOR_IN2 Y06
#define M_LOCK 		Y05

//POS terminal UART
#define M_POS_TX	Y03
#define M_POS_RX	Y18


#define GFCI_OUT 	Y24
#define M_RELAY_OUT Y19

//display and ADC common SPI
#define M_ADC_CS 	Y20

#define M_DISP_DC	Y23
#define M_DISP_RST	Y22
#define M_DISP_CS	Y21

#define M_SPI_MISO 	Y17
#define M_SPI_MOSI 	Y16
#define M_SPI_CLK 	Y15

#else
#error "EVSE pins not defined!"
#endif



#endif /* EVSEPINS_H_ */
