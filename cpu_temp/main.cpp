#include "byzance.h"




USBSerial	usb(0x1f00, 0x2012, 0x0001, false);

AnalogIn cpu_temp(ADC_TEMP);

AnalogIn   vrefint(ADC_VREF);   // Linear voltage regulator
AnalogIn   tempint(ADC_TEMP);   // Internal temperature sensor (see user manual)




// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){


	ByzanceLogger::init(&usb);

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){


}

void loop(){

#include "mbed.h"


    float temp = 0, vref = 0;
    float VDDA = 3.3;


    while(1) {
        temp = (VDDA * tempint.read() - 0.76f) / 0.0025f + 25.0f;
        vref = VDDA * vrefint.read();
        usb.printf("Temp: %f, Vref: %f\r\n", temp, vref);
        wait(1);
    }




}




