#include "byzance.h"
#include "WS2812.h"

#define COLS 6
#define ROWS 45
#define LEDS COLS*ROWS

WS2812 spi_wss(X14,LEDS);

Serial pc(Y00, Y01);

int colorbuf[LEDS] = {0,0,0};

void to_computer(const char* format, ...);

#define BYZANCE_OVER_USB 1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void set_row(int row, uint32_t color){
	if(row>ROWS)
		return;
	for(int i = 0; i<COLS; i++){
		if(i%2==0)
			colorbuf[row+ROWS*i]=color;
		else
			colorbuf[(ROWS-row-1)+ROWS*i]=color;
	}
	return;
}

void set_col(int col, uint32_t color){
	if(col>COLS)
		return;
	for(int i = 0; i<ROWS; i++){
		colorbuf[col*ROWS+i]=color;
	}
	return;
}

void set_pixel(int col, int row, uint32_t color){
	if(col>COLS || row > ROWS)
		return;
	if(col%2==0)
		colorbuf[row+ROWS*col]=color;
	else
		colorbuf[(ROWS-row-1)+ROWS*col]=color;
	return;
}

void fillbuf(uint32_t color){
	for(int i = 0; i<LEDS; i++){
		colorbuf[i] = color;
	}
}

void setupLights(int state) {
	if (1) {
	//if (state != currentState) {
        if (state == 0) {
            colorbuf[0] = 0xFF0000;
            colorbuf[1] = 0x000000;
            colorbuf[2] = 0x000000;
        } else if (state == 1) {
        	colorbuf[0] = 0x000000;
        	colorbuf[1] = 0x00FF00;
        	colorbuf[2] = 0x000000;
        } else if (state == 2) {
        	colorbuf[0] = 0x000000;
        	colorbuf[1] = 0x000000;
        	colorbuf[2] = 0x0000FF;
        } else if (state == 3) {
			colorbuf[0] = 0xFF0000;
			colorbuf[1] = 0x00FF00;
			colorbuf[2] = 0x0000FF;
		} else if (state == 4) {
			colorbuf[0] = 0x000000;
			colorbuf[1] = 0x000000;
			colorbuf[2] = 0x000000;
		} else if (state == 5) {
        	colorbuf[0] = 0xFFFFFF;
        	colorbuf[1] = 0xFFFFFF;
        	colorbuf[2] = 0xFFFFFF;
        } 
        spi_wss.write(colorbuf);
    }
}


void init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

void loop() {
	uint32_t val=0;
/*
	for(uint8_t i=0; i<COLS;i++){
		for(uint8_t j=0; j<ROWS; j++){
			set_pixel(i,j,16);
			spi_wss.write(colorbuf);
			ThisThread::sleep_for(500);
		}
	}
*/

	/* wave
	const char wave[] = {127,145,162,179,194,209,221,232,241,248,252,254,253,250,245,237,227,215,202,187,170,153,136,118,101,84,67,52,39,27,17,9,4,1,0,2,6,13,22,33,45,60,75,92,109,127};//{255,254,251,246,239,231,220,209,196,182,167,151,136,119,104,88,73,59,46,35,24,16,9,4,1,0,1,4,9,16,24,35,46,59,73,88,104,119,136,151,167,182,196,209,220,231,239,246,251,254,255};
	for(uint32_t j = 0; j<sizeof(wave); j++){
		for(uint32_t i = 0; i<sizeof(wave); i++){
			set_row((i+j)%ROWS,wave[i]|wave[i]<<8|wave[i]<<16);
		}
		spi_wss.write(colorbuf);
		ThisThread::sleep_for(10);
	}*/
/**/
	for(uint32_t i = 0; i<ROWS; i++){
		set_row(i,0xFFFFFF);
	}
	spi_wss.write(colorbuf);
	ThisThread::sleep_for(1000);

	/* from the middle on rows
	int start_index1=0;
	int start_index2=0;
	if(ROWS%2==0){
		start_index1 = ROWS>>1;
		start_index2 = ROWS-(ROWS>>1)-1;
	}else{
		start_index1 = ROWS>>1;
		start_index2 = ROWS>>1;
	}
	for(int i = 0; i<ROWS>>1; i++){
		printf("setting row %d and %d\n",start_index1,start_index2);
		set_row(start_index1,0x303030);
		set_row(start_index2,0x303030);
		start_index1++;
		start_index2--;
		spi_wss.write(colorbuf);
		ThisThread::sleep_for(10);
	}
	ThisThread::sleep_for(2000);
	fillbuf(0);
	spi_wss.write(colorbuf);
	ThisThread::sleep_for(1000);
	*/

	/* from the middle on cols
	int start_index1=0;
	int start_index2=0;
	if(ROWS%2==0){
		start_index1 = COLS>>1;
		start_index2 = COLS-(COLS>>1)-1;
	}else{
		start_index1 = COLS>>1;
		start_index2 = COLS>>1;
	}
	for(int i = 0; i<=COLS>>1; i++){
		printf("setting row %d and %d\n",start_index1,start_index2);
		set_col(start_index1,0x303030);
		set_col(start_index2,0x303030);
		start_index1++;
		start_index2--;
		spi_wss.write(colorbuf);
		ThisThread::sleep_for(100);
	}
	ThisThread::sleep_for(2000);
	fillbuf(0);
	spi_wss.write(colorbuf);
	ThisThread::sleep_for(1000);*/

	/* animation up and down
	for(uint8_t i=0; i<ROWS; i++){
		set_row(i,val|(val<<8)|(val<<16));
		val+=5;
		spi_wss.write(colorbuf);
		ThisThread::sleep_for(10);
	}
	for(uint8_t i=0; i<ROWS; i++){
		set_row(i,val|(val<<8)|(val<<16));
		val-=5;
		spi_wss.write(colorbuf);
		ThisThread::sleep_for(10);
	}*/
}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}

