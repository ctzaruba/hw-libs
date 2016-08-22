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
BYZANCE_DIGITAL_OUT(click1);

/*
 * analog out registrations
 */
BYZANCE_ANALOG_OUT(analog1);

bool button_clicked = 0;
static int click_counter;
char 	buffer[100];

void button_callback(){

	pc.printf((const char*)"Button pressed.\n\r");

	button_clicked = 1;
}


int main(int argc, char* argv[]){

    pc.baud(115200);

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

    while(true) {

    	if(button_clicked)
    	{
    		button_clicked=0;
    	    sprintf(buffer, "Click #%d", click_counter);
    	    click1(buffer);
    	    analog1(66.55f);
    	    out3(11, 22, 33, 44);
    	    test666("Frantisek", "Dobrota", 666, "rodak", "z blizke", 12346.789, true, "vesnice");
    	    click_counter++;
    	}

        Thread::wait(100);
    }
}
