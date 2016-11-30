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
#include "Serial.h"
#include "SerialBase.h"

InterruptIn 						button(USER_BUTTON);
Serial 								pc(SERIAL_TX, SERIAL_RX); // tx, rx
osThreadId 							main_thread_id;


#define THREAD_DEBUG 				0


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
	uint16_t len = 200;
	uint8_t data[len];
	message_struct msg;
	static uint8_t cislo = 0;

	pc.printf((const char*)"Rozsvitim: %d\n", cislo);

	LedModule::set(LED_ID_RED, 1);
	wait_ms(250);


	msg.topic.append(ByzanceCore::_fullID);
	msg.topic.append("/TopicName/OdDevice");
	//msg.payload = "payload poslany z device";

	CreateDummyData(data, len);
	data[(uint16_t)(len/2)] = 0;

	msg.payload.assign((char *)data, len);
	ByzanceCore::_sender->send_msg(&msg);

    pc.printf((const char*)"Button exit.\n\r");
    LedModule::set(LED_ID_RED, 0);
}


void user_init(void){
	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

    pc.baud(921600);

    pc.printf("Welcome to DEVICE (%s).\n\n", __TIME__);
    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
}


void ButtonFunCall(void){
	osSignalSet(main_thread_id, SGN_MAIN_BTN);	// Vola se s ID obsluhujiciho threadu a ciselm signalu.
}


int main(int argc, char* argv[]){
	BYZANCE_UNUSED_ARG(argv);	BYZANCE_UNUSED_ARG(argc);

	user_init();

    Byzance::init();
    Byzance::connect();

    button.rise(&ButtonFunCall);
    //button.mode(PullUp);

	while(true){
    	// Cekej na jakoliv signal.
    	osEvent evt = Thread::signal_wait(0, 2000);


        if (evt.value.signals & SGN_MAIN_BTN)  {
        	 pc.printf("[SIGNAL] SGN_MAIN_BTN\n");
        	 ButtonExecute();
        }

#if THREAD_DEBUG
        else if (evt.value.signals & SGN_MAIN_SENDER)  {
        	pc.printf("[SIGNAL] SGN_MAIN_SENDER\n");
        }

        pc.printf("%s\n", Byzance::_spi->is_locked() == BYZ_SPI_BUSY ? "busy" : "free");
#endif
    };
}

