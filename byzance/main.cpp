#include "mbed.h"

// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"
#include "Sender.h"

DigitalOut	ledRed(LED_RED);
DigitalOut	ledGreen(LED_GREEN);
//DigitalOut 	ledSys(LED_SYS);

InterruptIn button(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

bool							button_clicked = 0;
char							buffer[100];
uint8_t                    		pucData[700];
volatile uint8_t            	ucButton;

#define MEMORY_STATISTICS 		0

/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}


void ButtonExecute(){
	uint32_t uiLen = 20;
	message_struct msg;
	ItfEnum_TypeDef temp_it;

	ledRed = !ledRed;
	wait_ms(250);


	if(button.read() == 1){
		pc.printf((const char*)"Button pressed - LONG.\n\r");

		msg.topic.assign("001200224247430E20363439/info_in/bootloader");
		msg.payload.assign("{\"messageId\"      : \"SOME ID\" }");
		ByzanceCore::_sender->send_msg(&msg);

	}else{
		pc.printf((const char*)"Button pressed - SHORT.\n\r");


		pc.printf("-------------\n");
		pc.printf("Device list length = %d\n", DevList::list_length());

		for(uint8_t i = 0; i < DevList::list_length(); i++){
			temp_it = DevList::get_itf(DevList::get_full_id_at_index(i)) ;
			pc.printf("[%2d] 0x%04X   %s   %-9s  saved=%d\n",
					i,
					DevList::get_short_id(DevList::get_full_id_at_index(i)),
					DevList::get_full_id_at_index(i),
					temp_it == ITF_RS485 ? "ITF_RS485" : ( temp_it == ITF_NRF ? "ITF_NRF" : "ITF_ERR"),
					DevList::is_saved(i));
		}
		pc.printf("-------------\n");
	}



    pc.printf((const char*)"Button exit.\n\r");
	button_clicked = 1;
}



void ButtonFunCall(void){
    ucButton= 1;
}


int main(int argc, char* argv[]){
	ledGreen = 1; 	ledRed = 1; wait_ms(200);
	ledGreen = 0; 	ledRed = 0;



	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

    pc.baud(921600);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);


    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
    pc.printf("Waiting for init...\n");


    Byzance::init();
    pc.printf("Waiting for connection...\n");

    // pokud se byzance knihovně nepodaří připojit k serveru (vrátí nenulové číslo),
    // tak se resetne procesor a zkusí to znovu
    Byzance::connect();

	pc.printf("Connect passed\n");

    button.rise(&ButtonFunCall);
    //button.mode(PullUp);


    while(true) {

		#if MEMORY_STATISTICS
    	pc.printf("********************************************\n");
    	pc.printf("stack size = %d\n", Byzance::_mqttThread->stack_size());
    	pc.printf("free stack = %d\n", Byzance::_mqttThread->free_stack());
    	pc.printf("used stack = %d\n", Byzance::_mqttThread->used_stack());
    	pc.printf("max stack = %d\n", Byzance::_mqttThread->max_stack());
    	pc.printf("********************************************\n");
		#endif



        if(ucButton == 1){
            ButtonExecute();
            ucButton = 0;
        }
    	// bez nejakeho Thread::wait to zatim nefunguje,
    	// protoze main vlakno (asi) zabere 100% vykonu procesoru
    	// a nedostane se na byzance knihovnu
    	// mozna by stacilo main vlaknu snizit prioritu a zvysit prioritu vlaknum v byzance knihovne
        Thread::wait(500);
    }
}
