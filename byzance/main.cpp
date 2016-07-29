#include "mbed.h"

// nasledujici 2 radky jsou urceny pouze pro interni debug byzance knihovny
/*
#include "ByzanceLogger.h"
#define MQTT_DEBUG 1
*/

#include "byzance.h"

DigitalOut	ledRed(LED_RED);
DigitalOut	ledGreen(LED_GREEN);
//DigitalOut 	ledSys(LED_SYS);

InterruptIn button(USER_BUTTON);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

/*
 * digital in registrations
 */

BYZANCE_DIGITAL_IN (led_red, {
    ledRed = value;
    pc.printf("DIN1: %d \n", value);
})


BYZANCE_DIGITAL_IN(led_green, {
    ledGreen = value;
    pc.printf("DIN2: %d \n", value);
})

BYZANCE_DIGITAL_IN(din555, {
    pc.printf("DIN555: %d \n", value);
})

/*
 * analog in registrations
 */

BYZANCE_ANALOG_IN(pwmled1, {
    //ledPwm1 = value;
    pc.printf("AIN1: %f \n", value);
})

BYZANCE_ANALOG_IN(ain10, {
    pc.printf("AIN10: %f \n", value);
})

/*
 * message in registrations
 */

BYZANCE_MESSAGE_IN(test1, ByzanceString, ByzanceBool, ByzanceInt, {
    pc.printf("test1\n");
    pc.printf("arg1=%s\n", arg1);
    pc.printf("arg2=%d\n", arg2);
    pc.printf("arg3=%ld\n", arg3);
});

BYZANCE_MESSAGE_IN(test2, ByzanceFloat, ByzanceFloat, {
	pc.printf("test2\n");
	pc.printf("arg1=%f\n", arg1);
	pc.printf("arg2=%f\n", arg2);
});

/*
 * message out registrations
 */

//BYZANCE_MESSAGE_OUT(click1, ByzanceString);
BYZANCE_MESSAGE_OUT(out3, ByzanceInt, ByzanceInt, ByzanceInt, ByzanceInt);
BYZANCE_MESSAGE_OUT(test666, ByzanceString, ByzanceString, ByzanceInt, ByzanceString, ByzanceString, ByzanceFloat, ByzanceBool, ByzanceString);

/*
 * digital out registrations
 */
//BYZANCE_DIGITAL_OUT(clicked1);

/*
 * analog out registrations
 */
BYZANCE_ANALOG_OUT(analog1);

bool button_clicked = 0;
static int click_counter;
char 	buffer[100];
uint8_t	pucData[700];



/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}


void button_callback(){
	uint32_t uiLen = 200;
	ledRed = !ledRed;
	wait_ms(250);

	pc.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, uiLen);

   	//Wrls.SendData(pucData, uiLen);
    //Bus1.SendData(pucData, uiLen, SHORT_ID_BASE_ADD + 2);
    Byzance::_pBus->SendBin(32000, SHORT_ID_BASE_ADD + 2);

    //Byzance::_psDevList->print_dev_list();
    pc.printf((const char*)"Button exit.\n\r");

	button_clicked = 1;
}


int main(int argc, char* argv[]){
	ledGreen = 1; 	ledRed = 1; wait_ms(200);
	ledGreen = 0; 	ledRed = 0;


	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_DEBUG);
	ByzanceLogger::enable_prefix(false);

    pc.baud(115200);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Firmware build ID is %s\n", TOSTRING(__BUILD_ID__));
    // verze společné knihovny ByzanceCore
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_SUBMINOR);
    // verze specifické knihovny podle typu targetu
    pc.printf("%10s: %d.%d.%d;\n", (char*)BYZANCE_LIB_NAME, (unsigned int)BYZANCE_LIB_VERSION_MAJOR, (unsigned int)BYZANCE_LIB_VERSION_MINOR, (unsigned int)BYZANCE_LIB_VERSION_SUBMINOR);
    pc.printf("Waiting for connection...\n");

    // pokud se byzance knihovně nepodaří připojit k serveru (vrátí nenulové číslo),
    // tak se resetne procesor a zkusí to znovu
    uint32_t res = Byzance::connect();
	if(res==BYZANCE_IP_ERROR){
		pc.printf("Invalid IP or error\n");
		wait_ms(5000);
		NVIC_SystemReset();
	} else if (res==BYZANCE_LINKED_DOWN){
		pc.printf("Link is down\n");
		while(1);
	} else if (res!=0){
		NVIC_SystemReset();
	}

	pc.printf("Succesfully connected to MQTT broker\n");

	// připojí callback (adresu funkce button callback) při stisknutí tlačítka
    button.fall(&button_callback);

    //set_time(1467994200);

    /*
    char* vysledek;

    vysledek = setlocale(LC_ALL, "cs_CZ");
    if(vysledek==NULL){
    	pc.printf("Napicu\n");
    	wait_ms(2000);
    }


    //char buffer[32];
     */


    while(true) {

/*
    	  time_t rawtime;
    	  struct tm * timeinfo;
    	  char buffer [80];

    	  struct lconv * lc;

    	  time ( &rawtime );
    	  timeinfo = localtime ( &rawtime );

    	  int twice=0;

    	  do {
    	    pc.printf ("Locale is: %s\n", setlocale(LC_ALL,NULL) );

    	    strftime (buffer,80,"%c",timeinfo);
    	    pc.printf ("Date is: %s\n",buffer);

    	    lc = localeconv ();
    	    pc.printf ("Currency symbol is: %s\n-\n",lc->currency_symbol);

    	    setlocale (LC_ALL,"");
    	  } while (!twice++);
*/

    	// Pletlo se mi to tady,s Viktor:
    	/*if(button_clicked)
    	{
    		button_clicked=0;
    	    sprintf(buffer, "Click #%d", click_counter);
    	    click1(buffer);
    	    analog1(66.55f);
    	    out3(11, 22, 33, 44);
    	    test666("Frantisek", "Dobrota", 666, "rodak", "z blizke", 12346.789, true, "vesnice");
    	    click_counter++;
    	}*/

    	// bez nejakeho Thread::wait to zatim nefunguje,
    	// protoze main vlakno (asi) zabere 100% vykonu procesoru
    	// a nedostane se na byzance knihovnu
    	// mozna by stacilo main vlaknu snizit prioritu a zvysit prioritu vlaknum v byzance knihovne
        Thread::wait(100);
    }
}
