#include "byzance.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx
DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);
InterruptIn button(USER_BUTTON);

/*
 * digital in registrations
 */

BYZANCE_DIGITAL_IN (led_red, {
    ledRed = value;
    pc.printf("DIN1: %d \n", value);
})


BYZANCE_DIGITAL_IN(led_green, {
    ledGrn = value;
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

BYZANCE_MESSAGE_OUT(click1, ByzanceString);
BYZANCE_MESSAGE_OUT(out3, ByzanceInt, ByzanceInt, ByzanceInt, ByzanceInt);
BYZANCE_MESSAGE_OUT(test666, ByzanceString, ByzanceString, ByzanceInt, ByzanceString, ByzanceString, ByzanceFloat, ByzanceBool, ByzanceString);

/*
 * digital out registrations
 */
BYZANCE_DIGITAL_OUT(clicked1);

/*
 * analog out registrations
 */
BYZANCE_ANALOG_OUT(analog1);

void button_callback(){

	// vypíše do terminálu
    pc.printf("Button clicked!\n");


    /*
     *
     * BLBE JE TO, ZE POKUD SEM DO CALLBACKU DAM KTEROUKOLIV Z NASICH FUNKCI
     * PROCESOR ZAMRZNE
     * V MAINU FUNKCE FUNGUJI OK
     * MUZE TO BYT S TIM, ZE TOTO JE PRERUSENI A V PRERUSENI SE BLBE PRACUJE S TIMERAMA/DELAYEMA A TAK,
     * PROTOZE JSOU TO VETSINOU TAKY PRERUSENI
     *
    static int click_counter;
	char buffer[100];
    sprintf(buffer, "Click #%d", click_counter);
    click1(buffer);
    analog1(66.55f);
    out3(11, 22, 33, 44);
    test666("Frantisek", "Dobrota", 666, "rodak", "z blizke", 12346.789, true, "vesnice");
    click_counter++;
    */
}

int main(int argc, char* argv[])
{
    pc.baud(115200);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Build ID is %s\n", TOSTRING(__BUILD_ID__));
    pc.printf("Waiting for connection...\n");

    // pokud se byzance knihovně nepodaří připojit k serveru (vrátí nenulové číslo),
    // tak se resetne procesor a zkusí to znovu
	if(Byzance::connect()) NVIC_SystemReset();
	pc.printf("Succesfully connected to MQTT broker\n");

	// připojí callback (adresu funkce button callback) při stisknutí tlačítka
    button.fall(&button_callback);

    while(true) {

    	// bez nejakeho Thread::wait to zatim nefunguje,
    	// protoze main vlakno (asi) zabere 100% vykonu procesoru
    	// a nedostane se na byzance knihovnu
    	// mozna by stacilo main vlaknu snizit prioritu a zvysit prioritu vlaknum v byzance knihovne
        Thread::wait(1);
    }
}
