#include "byzance.h"
#include "ST7565.h"


ST7565 *glcd;


void init(){

	wait_ms(10);

	PinName MOSI = X14;
	PinName MISO = X12;
	PinName CLK = X10;
	PinName A0 = X00;
	PinName RST = X01;
	PinName CS = X02;

	//New display instance -  MOSI MISO SCLK A0 RST CS
	glcd = new ST7565(MOSI, MISO, CLK, A0, RST, CS);

	// Init display
	glcd->begin();

	// Display grafical memory
	glcd->display();

	ThisThread::sleep_for(500);

	// Clear graphic memory and display blank page
	glcd->clear();
}

void loop(){


	char *str = "Hello World";

	// write a text on position x = 0, y = 0 (coordinates means top left corner of the text)
	glcd->drawstring(0,0,str);


	// Draw rect x0, y0, width, height, color -> 0 or 1
	glcd->drawrect(20, 20, 60, 30, 1);
	glcd->fillrect(23, 23, 54, 24, 1);

	// Draw circle x0,y0,radius, color
	glcd->drawcircle(50, 35, 8, 0);
	glcd->drawline(0, 10, 127, 10, 1);

	// Setpixel x,y,color -> 0 or 1
	glcd->setpixel(50,35, 0);

	// Display changes
	glcd->display();

	ThisThread::sleep_for(500);
}





