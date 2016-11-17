#include "mbed.h"
#include "byzance.h"
#include "ESP8266.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

int main() {

	// clock pro ethernetovy radic
	// zatim docasne
	HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);
	pc.baud(115200);

	pc.printf("Hello world\n");


	ESP8266 *_wifi;


	_wifi->init(115200);
	_wifi->run();

	// aby nastartovala wifina
	wait_ms(5000);

	char buffer[100];

	string pomocny_string;

	uint32_t i = 0;

	/*
	 * Nasere do wifiny nekolik zprav
	 */

	/*
	 * MQTT
	 */
	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do MQTT socketu pres 2 parametry", (int)i);
		_wifi->write(SOCKET_MQTT, buffer, strlen(buffer));
	}

	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do MQTT socketu pres string", (int)i);
		pomocny_string.assign(buffer, strlen(buffer));
		_wifi->write(SOCKET_MQTT, pomocny_string);
	}

	/*
	 * HTTP
	 */
	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do HTTP socketu pres 2 parametry", (int)i);
		_wifi->write(SOCKET_HTTP, buffer, strlen(buffer));
	}

	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do HTTP socketu pres string", (int)i);
		pomocny_string.assign(buffer, strlen(buffer));
		_wifi->write(SOCKET_HTTP, pomocny_string);
	}

	/*
	 * COMMAND
	 */
	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do COMMAND pres 2 parametry", (int)i);
		_wifi->write(SOCKET_COMMAND, buffer, strlen(buffer));
	}

	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do COMMAND pres string", (int)i);
		pomocny_string.assign(buffer, strlen(buffer));
		_wifi->write(SOCKET_COMMAND, pomocny_string);
	}

	/*
	 * UNKNOWN
	 */
	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do UNKNOWN pres 2 parametry", (int)i);
		_wifi->write(SOCKET_UNKNOWN, buffer, strlen(buffer));
	}

	for(i=0; i<3; i++){
		sprintf(buffer, "Toto je zprava %d do UNKNOWN pres string", (int)i);
		pomocny_string.assign(buffer, strlen(buffer));
		_wifi->write(SOCKET_UNKNOWN, pomocny_string);
	}

    while(1){



    	// bez thread wait to zatim nefunguje, nedostanou se tak ke zpracovani jine vlakna
    	Thread::wait(10);

    }

}
