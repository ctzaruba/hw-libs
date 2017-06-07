#include "byzance.h"
#include "WS2812.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

#define NUMBER_OF_LEDS 	28

WS2812 spi_wss(X14, NUMBER_OF_LEDS);

void fill_colorbuff(int* buff, int bufflen, int num);

int* colorbuf;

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

}

void loop(){

	for(uint32_t i=0; i<NUMBER_OF_LEDS; i++){
		//int number_enabled = 10;
		fill_colorbuff(colorbuf, NUMBER_OF_LEDS, (int)i);
		spi_wss.write(colorbuf);
		Thread::wait(50);
	}

	for(uint32_t i=NUMBER_OF_LEDS; i>0; i--){
		//int number_enabled = 10;
		fill_colorbuff(colorbuf, NUMBER_OF_LEDS, (int)i);
		spi_wss.write(colorbuf);
		Thread::wait(50);
	}
}

void fill_colorbuff(int* buff, int bufflen, int num){

	uint32_t leds = 0;

	if(num>bufflen) {
		leds = bufflen;
	} else {
		leds = num;
	}

	uint32_t i = 0;

	// clear buffer
	for(i=0; i<bufflen; i++){
		buff[i] = 0;
	}

	// fill buffer
	for(i = 0; i<leds; i++){

		// calculate graduate color
		buff[i] = 0x00FF00+0x080000*i - 0x0800*i;

	}
}
