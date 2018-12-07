#include "byzance.h"
#include "ms5637.h"

I2C 			i2c(Y20, Y21);	// I2C for MS5637 - data, clk
ms5637 			ms(&i2c);		// MS5637
DigitalIn 		bt(X08);
DigitalOut 		L1(X10);		//green
DigitalOut 		L2(X07);		//yellow
DigitalOut 		L3(X05);		//red

//to blocko
ANALOG_OUTPUT(temperature);	//float - temperature
ANALOG_OUTPUT(pressure);	//float pressure
DIGITAL_INPUT(LED_RED,{		//switch yellow diode
		L3=value;
})

DIGITAL_INPUT(LED_YELLOW,{	//switch red diode
		L2=value;
})

DIGITAL_OUTPUT(btn);

int err;
#define BYZANCE_OVER_USB 0

void to_computer(const char* format, ...);

#if BYZANCE_OVER_USB
USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void bt_cb(){
	L2=!L2;
}

void pre_init(){

#if BYZANCE_OVER_USB
	ByzanceLogger::init(&usb);
#else
	ByzanceLogger::init(&pc);
	pc.baud(115200);
#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	i2c.frequency(400000);	// Set I2C frequency
	ms.cmd_reset();			// reset MS5637
	L1=0;
	L2=0;
	L3=0;
	bt.mode(PullUp);

}

void loop(){

	/*
	 * reading data from  MS5637
	 * pressure and temperature
	 */
	static uint8_t last_bt=bt,i=0;
	i++;

	if(i%10==0){		//blink green every 200ms
		L1=!L1;
	}

	if(i%50==0){		//measure temp and pressure very 1s
		float t = ms.calcTemp();
		float p = ms.calcPressure();
		temperature(t);		//send it to blocko
		pressure(p);

		to_computer("t: %.2f deg\n", t);
		to_computer("p: %.1f mB (relative)\n", p);
	}

	if(last_bt!=bt){
		if(last_bt==1){
			//L2=!L2;
			btn(0);	//button pushed down
		}else{
			btn(1);		//button rised
		}
		last_bt=bt;
	}

	ThisThread::sleep_for(20);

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


