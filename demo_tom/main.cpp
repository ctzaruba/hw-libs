/****************************************
 * Popis programu                       *
 ****************************************
 *
 * Zaregistruju si 2 tlačítka - Up a Down.
 * To jsou moje digitální vstupy.
 * Zaregistruju si ledPwm, to je můj analogový výstup.
 * Pokud stisknu tlačítko Up, pošle se informace do Blocka.
 * Pokud stisknu tlačítko Down, pošle se informace do Blocka.
 * V Blocku musí být naprogramované, co se stane.
 * Např. při tlačítku Up se zvýší jas LEDky a při Down se sníží.
 *
 * Dále si inicializuju uživatelské tlačítko na desce.
 * Toto záměrně neregistruju do Blocka, ale slouží mi jenom lokálně.
 * Taktéž si zaregistruju message out zpávu.
 * Zprávu navážu uvnitř yody na tlačítko.
 * Ve zprávě se po stisknutí tlačítka odešle do Blocka počet stisknutí tlačítka jako string.
 *
 * Dále, pokud přijde z blocka digital IN, tak to rozsvítí/zhasne zelenou ledku na desce.
 *
 * Nakonec si zaregistruju Message In. Pokud mi z blocka nějaká zpráva přijde, vypíšu ji do terminálu.
 *
 */

/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * inicializuju si LEDky (na desce)
 */
DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GRN);

/*
 * inicializuju si LEDky (vlastní)
 */
PwmOut		ledTom(X05);

/*
 * inicializuju si USR tlačítko (na desce)
 * co se stane po stisku tlačítka musím ošetřit v jeho callbacku
 * callback si zaregistruju v kódu funkcí btnUsr.fall(&nazev_funkce);
 *
 */
InterruptIn btnUsr(USER_BUTTON);

/*
 * inicializuju si vlastní tlačítka
 * co se stane po stisku tlačítka musím ošetřit v jeho callbacku
 * callback si zaregistruju v kódu funkcí
 * btnUp.fall(&nazev_funkce);
 * btnDown.fall(&nazev_funkce);
 *
 * InterruptIn je default pull down, takže se pin musí připojit proti VCC.
 */
InterruptIn btnUp(X00);
InterruptIn btnDown(X02);

/*
 * inicializuju si sériovou linku
 */
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

/*
 * Zaregistruju si digitální vstupy
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */
BYZANCE_DIGITAL_IN (led_green, {
    ledGrn = value;
    pc.printf("led_green: %d \n", value);
})

/*
 * Zaregistruju si analogové vstupy.
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */
BYZANCE_ANALOG_IN(led_pwm, {
    ledTom = value;
    pc.printf("led_pwm: %f \n", value);
})

/*
 * Zaregistruju si message vstupy.
 * (to, co mi přijde z Blocka DO desky)
 * Budou vidět v Blocku.
 */

BYZANCE_MESSAGE_IN(msg, ByzanceString, {
    pc.printf("message_in=%s\n", arg1);
});

/*
 * Zaregistruju si message výstupy.
 * (to, co mi přijde z Blocka Z desky)
 * Budou vidět v Blocku.
 */
BYZANCE_MESSAGE_OUT(message_out_counter, ByzanceString);

/*
 * Zaregistruju si digitální výstupy.
 * (to, co mi přijde z Blocka Z desky)
 * Budou vidět v Blocku.
 */
BYZANCE_DIGITAL_OUT(dig_out_btn_up);
BYZANCE_DIGITAL_OUT(dig_out_btn_down);

/*
 * Proměnné potřebné pro program.
 */
volatile bool button_usr_clicked		= 0;
volatile bool button_up_state			= 0;
volatile bool button_up_last_state		= 0;
volatile bool button_down_state			= 0;
volatile bool button_down_last_state 	= 0;

int button_usr_counter = 0;

/*
 * Callback, který bude vyvolán po stisku USR tlačítka.
 * Tento callback si registruju v uživatelském kódu.
 */
void button_usr_fall_callback(){
	pc.printf((const char*)"Button USR clicked.\n");
	button_usr_clicked = 1;
}

/*
 * Callback, který bude vyvolán po stisku externího tlačítka UP.
 * Tento callback si registruju v uživatelském kódu.
 */
void button_up_fall_callback(){
	pc.printf((const char*)"Button UP clicked.\n");
	button_up_state = 1;
}

/*
 * Callback, který bude vyvolán po stisku externího tlačítka UP.
 * Tento callback si registruju v uživatelském kódu.
 */
void button_up_rise_callback(){
	pc.printf((const char*)"Button UP released.\n");
	button_up_state = 0;
}

/*
 * Callback, který bude vyvolán po stisku externího tlačítka DOWN.
 * Tento callback si registruju v uživatelském kódu.
 */
void button_down_fall_callback(){
	pc.printf((const char*)"Button DOWN clicked.\n");
	button_down_state = 1;
}

/*
 * Callback, který bude vyvolán po stisku externího tlačítka DOWN.
 * Tento callback si registruju v uživatelském kódu.
 */
void button_down_rise_callback(){
	pc.printf((const char*)"Button DOWN released.\n");
	button_down_state = 0;
}

int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);

    /*
     * Připojení na Byzance servery.
     */
    pc.printf("Waiting for connection...\n");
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

	/*
	 * připojí callback, do kterého program skočí po stisku tlačítka USR
	 */
    btnUsr.fall(&button_usr_fall_callback);

	/*
	 * připojí callback, do kterého program skočí po stisku externě připojeného tlačítka UP
	 */
    btnUp.fall(&button_up_fall_callback);
    btnUp.rise(&button_up_rise_callback);
    btnUp.mode(PullDown); // toto musi byt za attachnuti callbacku

	/*
	 * připojí callback, do kterého program skočí po stisku externě připojeného tlačítka UP
	 */
    btnDown.fall(&button_down_fall_callback);
    btnDown.rise(&button_down_rise_callback);
    btnDown.mode(PullDown); // toto musi byt za attachnuti callbacku

    /*
     * běh programu
     */
    while(true) {

    	/*
    	 * proměnnou, co jsem naplnil v callbacku USR tlačítka si přečtu
    	 * a pokud nabývá nenulové hodnoty, provedu funkce,
    	 * co mají nastat po zmáčknutí tlačítka
    	 */
    	if(button_usr_clicked)
    	{
    		button_usr_clicked=0;
    		button_usr_counter++;

    		char buffer[100];
    		sprintf(buffer, "Pocet stisknuti = %d\n", button_usr_counter);

    		/*
    		 * Toto je funkce, kterou jsem si před startem programu zaregistroval
    		 * takže bude vidět v Blocku.
    		 */
    		message_out_counter(buffer);
    	}

    	/*
    	 * proměnnou, co jsem naplnil v callbacku USR tlačítka si přečtu
    	 * pokud se změnila oproti předchozí kontrole, stisknul/pustil jsem tlačítko
    	 */
    	if(button_up_state!=button_up_last_state)
    	{
    		button_up_last_state = button_up_state;

   			dig_out_btn_up(button_up_state);

   			pc.printf("button_up_clicked = %d\n", button_up_state);
    	}

    	if(button_down_state!=button_down_last_state)
    	{
    		button_down_last_state = button_down_state;

   			dig_out_btn_down(button_down_state);

   			pc.printf("button_down_clicked = %d\n", button_down_state);
    	}

        Thread::wait(100);
    }
}
