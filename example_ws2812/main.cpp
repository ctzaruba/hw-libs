#include "byzance.h"
#include "WS2812.h"

WS2812 wss(X05, 3, 5, 22, 22, 5);

Serial pc(SERIAL_TX, SERIAL_RX);

int colorbuf[3] = {0,0,0};
int currentState = -1;
bool buttonLastState = 0;

void setupLights(int state) {
    if (state != currentState) {
        if (state == 0) {
            colorbuf[2] = 0xFF0000;
            colorbuf[1] = 0;
            colorbuf[0] = 0;
        } else if (state == 1) {
            colorbuf[2] = 0xFF0000;
            colorbuf[1] = 0xFFBB00;
            colorbuf[0] = 0;
        } else if (state == 2) {
            colorbuf[2] = 0;
            colorbuf[1] = 0;
            colorbuf[0] = 0x00FF00;
        } else if (state == 3) {
            colorbuf[2] = 0;
            colorbuf[1] = 0xFFBB00;
            colorbuf[0] = 0;
        } 
        wss.write(colorbuf);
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

    wss.useII(WS2812::BC_GLOBAL);
    wss.setII(0x7F);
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

