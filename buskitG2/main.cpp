/*
 * main.cpp
 *
 *  Created on: 27. 7. 2016
 *      Author: Viktor
 */


#include "mbed.h"

// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"


DigitalOut		ledRed(LED_RED);
DigitalOut		ledGreen(LED_GREEN);
DigitalOut 		ledSys(LED_SYS);
InterruptIn 	button(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

uint8_t 		pucData[700];
volatile uint8_t			ucButton;


/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}



void ButtonExecute(void){
	uint32_t uiLen = 50;

	ledRed = !ledRed;
	wait_ms(200);

	pc.printf((const char*)"Button pressed.\n\r");


	CreateDummyData(pucData, uiLen);

	//Byzance::_pBus->SendData(pucData, uiLen, SHORT_ID_YODA);
	Byzance::digital_output_set_value("PokusnaImplementace", true);
	Thread::wait(200);
	Byzance::analog_output_set_value("Teplota", 123.456);

	Thread::wait(1200);
	Byzance::device_outcomming_message("/NazevTopicOdpovedi", strlen("/NazevTopicOdpovedi"), "Toto je payload", strlen("Toto je payload"));


	pc.printf((const char*)"Button exit.\n\r");
}


void ButtonFunCall(void){
	ucButton= 1;
}


void callback_connection_change(int16_t value){
	 pc.printf("[DEVICE] >>> Enemurace uspesne ukoncena (ShortID=0x%04X)\n", value);
	 Byzance::_sysLedSpeed = 1;
}





int main(int argc, char* argv[]){
	ledGreen = 1; 	ledRed = 1; ledSys = 1; wait_ms(200);
	ledGreen = 0; 	ledRed = 0; ledSys = 0;

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

    pc.baud(115200);

    pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);

    Byzance::init();

    Byzance::connect();
    Byzance::attach_connection_change(&callback_connection_change);
    button.rise(&ButtonFunCall);



    while(true){
    	if(Byzance::is_connected())
    		pc.printf("----\nDevice je pripojeny 0x%04X\n-----\n", *(Byzance::_pBus->psItf->psMyShortID));
    	else
    		pc.printf("----\nDevice NENI pripojeny\n-----\n");
    	Thread::wait(1000);


		if(ucButton == 1){
			ButtonExecute();
			ucButton = 0;
		}
    };
}
