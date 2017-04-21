#include "byzance.h"
#include "WS2812.h"

WS2812 spi_wss(X14, 3);

Serial pc(SERIAL_TX, SERIAL_RX);

int colorbuf[3] = {0,0,0};
int currentState = -1;
bool buttonLastState = 0;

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
        currentState = state;
    }
}


DigitalOut	buttonLed(X01);
DigitalIn	buttonIn(X00);

ANALOG_OUTPUT(lightStateFeedback)

ANALOG_INPUT(lightsState, {
    const int newState = round(value);
    lightStateFeedback(value);
    setupLights(newState);
    pc.printf((const char*)"state = %d\n", value);
});

DIGITAL_OUTPUT(userButtonOutput);

void init(){
    pc.baud(115200);

    buttonIn.mode(PullUp);

    //spi_wss.useII(WS2812::BC_GLOBAL);
    //spi_wss.setII(0x7F);
}

void loop() {

	if(buttonIn != buttonLastState)
	{
		buttonLastState = buttonIn;
		userButtonOutput(buttonIn);
		pc.printf((const char*)"button pressed\n");
	}

	Thread::wait(100);
}

