#include "byzance.h"

/*
 *
 * Timer counter - because we will measure power every second
 *
 */
int timerCounter = 0;

/*
 *
 * common user interface
 *
 */
DigitalOut userLed(X00);

/*
 *
 * Specific trash driver ports
 *
 */
float measuredPowAverage = 0;
AnalogIn measurePow(X04);  //ADC for measure current

/*
 *
 * Init serial communication
 * 2
 */
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

/*
 *
 * Main light controll input from Blocko
 *
 */
DIGITAL_INPUT(externalLightInput, {
    userLed = value;
});

/*
 *
 * Measured value for blocko
 *
 */
ANALOG_OUTPUT(measuredOutput);

void init() {

	ByzanceLogger::init_serial(SERIAL_TX, SERIAL_RX);
	ByzanceLogger::set_level(LOGGER_LEVEL_LOG);
	ByzanceLogger::enable_prefix(false);

    pc.baud(115200);

}

void loop() {
    measuredPowAverage += (float)measurePow;

   //  send measured power to blocko every second 2
    if (timerCounter >= 20) {
        const float outputVal = measuredPowAverage / 20.0f;
        pc.printf((const char*)"measured value %f\n",outputVal);

       measuredOutput(outputVal);
        timerCounter = 0;
        measuredPowAverage = 0.0f;
    }


   timerCounter++;
    Thread::wait(10);
}
