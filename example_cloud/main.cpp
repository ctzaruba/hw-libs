#include "byzance.h"
#include "WS2812.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

#define NUMBER_OF_LEDS 	19

WS2812 spi_wss(X14, NUMBER_OF_LEDS);

int* colorbuf;

#define ALIVE_INTERVAL 63.0
#define ALIVE_ROTATIONS 3
#define LIGHTNING_RAND 100

/*
 * colors
 */
#define COLOR_RED 0xff0000
#define COLOR_BLACK 0x000000
#define COLOR_PATRICK COLOR_BLACK
#define COLOR_YELLOW 0xffff00
#define COLOR_WHITE 0xffffff
#define COLOR_LIGHTBLUE 0x99ccff

DigitalIn cidlo(X01);

int nahodne_cislo1;
int nahodne_cislo2;
int rand_wait;

Timer t;

void lightning();
void alive();

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	ByzanceLogger::init(&pc);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

void init(){

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
    pc.printf("get_chip_hash = 0x%08X\n", get_chip_hash());

    colorbuf = (int*)malloc(sizeof(int)*NUMBER_OF_LEDS);

    // clear
    for(int i = 0; i<NUMBER_OF_LEDS; i++){
    	colorbuf[i] = COLOR_PATRICK;
    }

    t.start();

}

void loop(){

	//Alive mode
	if(t.read()>ALIVE_INTERVAL){

		pc.printf("Timer case, timer=%3.3f\n", t.read());

		t.reset();

		alive();


	// Lightning mode
	} else if(cidlo){

		pc.printf("Lightning case, timer = %3.3f\n", t.read());

		lightning();

	} else {

		pc.printf("Clean case, timer=%3.3f\n", t.read());

		for(int j = 0; j<NUMBER_OF_LEDS; j++){
			colorbuf[j] = COLOR_PATRICK;
		}
		spi_wss.write(colorbuf);
	}
}

void lightning(){

	//for(int i = 0; i<2; i++){

		// clear
		for(int j = 0; j<NUMBER_OF_LEDS; j++){
			colorbuf[j] = COLOR_PATRICK;
		}

		nahodne_cislo1 = rand()%NUMBER_OF_LEDS;
		nahodne_cislo2 = rand()%NUMBER_OF_LEDS;

		colorbuf[nahodne_cislo1] = COLOR_WHITE;
		colorbuf[nahodne_cislo2] = COLOR_LIGHTBLUE;
		spi_wss.write(colorbuf);

		//rand_wait = rand()%LIGHTNING_RAND;
		Thread::wait(LIGHTNING_RAND);
	}
//}

void alive(){

	for(int k = 0; k<ALIVE_ROTATIONS; k++){
		for(int i = 0; i<NUMBER_OF_LEDS; i++){

			// clear
			for(int j = 0; j<NUMBER_OF_LEDS; j++){
				colorbuf[j] = 0x000000;
			}

			colorbuf[(i+0)%NUMBER_OF_LEDS] 	= 0x0033cc;
			colorbuf[(i+1)%NUMBER_OF_LEDS] 	= 0x0033cc;
			colorbuf[(i+2)%NUMBER_OF_LEDS] 	= 0x0033cc;
			colorbuf[(i+3)%NUMBER_OF_LEDS] 	= 0xffffff;
			colorbuf[(i+4)%NUMBER_OF_LEDS] 	= 0xffffff;
			colorbuf[(i+5)%NUMBER_OF_LEDS] 	= 0xffffff;

			spi_wss.write(colorbuf);

			Thread::wait(100);

			if(cidlo) return;

		}
	}

}
