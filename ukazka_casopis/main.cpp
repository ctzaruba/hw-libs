/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

/*
 * inicializuju si LEDky (na desce)
 */
DigitalOut	ledRed(LED_RED);

/*
 * inicializuju si USR tlačítko (na desce)
 * co se stane po stisku tlačítka musím ošetřit v jeho callbacku
 * callback si zaregistruju v kódu funkcí btnUsr.fall(&nazev_funkce);
 *
 */
InterruptIn btnUsr(USER_BUTTON);

/*
 * inicializuju si sériovou linku
 */
Serial pc(SERIAL_TX, SERIAL_RX);

bool button_usr_clicked;

int click_counter;

char buffer[100];

/*
 * Zaregistruju si message výstupy.
 * (to, co mi přijde z Blocka Z desky)
 * Budou vidět v Blocku.
 */
BYZANCE_MESSAGE_OUT(message_out_counter, ByzanceString);

/*
 * Callback, který bude vyvolán po stisku USR tlačítka.
 * Tento callback si registruju v uživatelském kódu.
 */
void button_usr_fall_callback(){
	button_usr_clicked = 1;
}

/*
 * Hlavní programová smyčka
 */
int main(int argc, char* argv[]){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);

    /*
     * Připojení na Byzance servery.
     */
    Byzance::init();
    Byzance::connect();

  /*
	 * připojí callback, do kterého program skočí po stisku tlačítka USR
	 */
    btnUsr.fall(&button_usr_fall_callback);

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

    		sprintf(buffer,"Pocet stisknuti tlacitka %d\n", click_counter);

    		/*
    		 * Toto je funkce, kterou jsem si před startem programu zaregistroval
    		 * takže bude vidět v Blocku. Touto funkcí se vše odešle na byzance servery.
    		 */
    		message_out_counter(buffer);
    	}

        Thread::wait(100);
    }
}
