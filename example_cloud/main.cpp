#include "byzance.h"
#include "WS2812.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

#define NUMBER_OF_LEDS 	24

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
DigitalOut led(X05);

InterruptIn tlacitko(USR);

int nahodne_cislo1;
int nahodne_cislo2;
int rand_wait;

Timer t;

void faded();

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	ByzanceLogger::init(&pc);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

	pc.baud(115200);
}

int increment;

bool tlacitko_stisk;

void function_tlacitko(){
	tlacitko_stisk = true;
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

    tlacitko.fall(&function_tlacitko);

    increment = 0xff/NUMBER_OF_LEDS;

}

void loop(){
	 for(int i = 0; i<NUMBER_OF_LEDS; i++){
	    	colorbuf[i] = COLOR_PATRICK;
	    }
	if(tlacitko_stisk){
		faded();
		tlacitko_stisk = false;
	}
}

////////////////////////////////////////////////////////
void faded(){
	/*
	for(int i = 0; i<NUMBER_OF_LEDS; i++){
		for(int j = 0; j<NUMBER_OF_LEDS; j++){
			colorbuf[i] += (increment*j)<<16;
			colorbuf[i] += (increment*j)<<8;
			colorbuf[i] += (increment*j)<<0;
			spi_wss.write(colorbuf);
			Thread::wait(10);
		}
	}
*/

		// clear
		for(int j = 0; j<NUMBER_OF_LEDS; j++){
			colorbuf[j] = COLOR_WHITE;
			spi_wss.write(colorbuf);
			Thread::wait(10);
		}
		led = !led;
		Thread::wait(100);

		for(int k = 0; k<NUMBER_OF_LEDS; k++){
			colorbuf[k] = COLOR_PATRICK;
			spi_wss.write(colorbuf);
			Thread::wait(50);
		}

}
