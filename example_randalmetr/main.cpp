#include "byzance.h"
#include "WS2812.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

AnalogIn	sense(X04);

#define NUMBER_OF_LEDS 	30

WS2812 spi_wss(X14, NUMBER_OF_LEDS);

void fill_colorbuff(int* buff, int bufflen, int num);

int* colorbuf;

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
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
	//pc.printf("ip=%s\n", Byzance::get_ip_address());
	//Thread::wait(10);
	//float f = sense.read();
	//float voltage =(sense.read()*(4096.0/3.3));
	float lowest = 100;
	float highest = 0;
	float result = 0;

	float avg_h = 0;
	float avg_l	= 0;

	for(uint32_t i=0; i<10; i++){

		// nasbira si ze 100 hodnot nejnizsi a nejvyssi
		for(uint32_t j = 0; j<100; j++){
			float f = sense.read();
			if(f<lowest)	lowest = f;
			if(f>highest)	highest = f;
		}

		// zprumeruje z nekolika hodnot
		avg_h+=highest;
		avg_l+=lowest;
	}

	result = (avg_h-avg_l);

	result*=20;

	// odstrani DC offset
	result-= 5.0;

	// podteceni
	if(result<0.0) result = 0.0;

	pc.printf("%03d\r\n", (int)result);

	fill_colorbuff(colorbuf, NUMBER_OF_LEDS, (int)result);

	spi_wss.write(colorbuf);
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
		/*
		if(i<10){
			buff[i] = 0x00FF00;
		} else if((i>=10)&&(i<20)){
			buff[i] = 0x00FF00+0x140000*(i-10) - 0x1400*(i-10);
		} else {
			buff[i] = 0xFF0000;
		}
		*/

		buff[i] = 0x00FF00+0x080000*i - 0x0800*i;

	}
}
