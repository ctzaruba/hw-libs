#include "byzance.h"
#include "MHZ19B.h"
#include "LDRSensor.h"
#include "RCWL0516.h"
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "NoiseMeter.h"

// HW-1408
#define SHT_TEMPERATURE_OFFSET		10.67
#define SHT_HUMIDITY_COEFFICIENT	1.75

#define NUMBER_OF_VALUES 7
#define LDR_FILTER_COEFF 0.995
#define UPDATE_PERIOD_MIN	1000			//1 s
#define UPDATE_PERIOD_MAX	24*60*60*1000	//1 d
#define UPDATE_PERIOD_DEFAULT 5*60*1000		//5 m
#define BYZANCE_OVER_USB 0	//possible to disable permanent outputs

EventQueue queue;
uint32_t update_period[NUMBER_OF_VALUES];
int update_id[NUMBER_OF_VALUES];
float lux_filtered;
uint32_t tmp32 = 0;
#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

I2C 		i2c(X07,X06);	// initiate I2C
SHT21 		sht(&i2c);		// SHT21
ms5637 		ms(&i2c);		// MS5637
MHZ19B co2(X03);
RCWL0516 mot(X02,&queue);
LDRSensor ldr(X04);
NoiseMeter mic(X00);

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);




MESSAGE_OUTPUT(blocko_output,STRING,FLOAT);
MESSAGE_OUTPUT(OUT_TimeSettingMessage,STRING,INTEGER);



enum{
	ARR_TEMPERATURE = 0,
	ARR_HUMUDITY,
	ARR_PRESSURE,
	ARR_MOTION,
	ARR_CO2,
	ARR_LIGHT,
	ARR_NOISE
};

void send_values(uint32_t arr){
	to_computer("sending type %d\n",arr);
	float value;
	switch(arr){
	case ARR_TEMPERATURE:
		value = sht.readTemp();
		value -= SHT_TEMPERATURE_OFFSET;
		if(value > -60.0  && value < 80.0 ){
			blocko_output("temperature",value);
		}else{
			Console::error("temperature error\n");
		}
		break;
	case ARR_HUMUDITY:
		value = sht.readHumidity();
		value *= SHT_HUMIDITY_COEFFICIENT;
		if(value >= 0.0 && value <= 100.0){
			blocko_output("humidity",value);
		}else{
			Console::error("humidity error\n");
		}
		break;
	case ARR_PRESSURE:
		value = ms.calcPressure();
		if(value > 0.0 && value <= 1500.0){
			blocko_output("pressure",value);
		}else{
			Console::error("pressure error\n");
		}
		break;
	case ARR_MOTION:
		value = mot.get_motion()*100;
		if(value >= 0.0 && value <= 100.0){
			blocko_output("motion",value);
		}else{
			Console::error("mot_percent error\n");
		}
		break;
	case ARR_CO2:
		value = co2.get_ppm();
		if(value > 0 && value <= 2000.0){
			blocko_output("co2",value);
		}else{
			Console::error("CO2 sensor error\n");
		}
		break;
	case ARR_LIGHT:
		if(lux_filtered >= 0.0){
			blocko_output("light",lux_filtered);
		}else{
			Console::error("light detector error\n");
		}
		break;
	case ARR_NOISE:
		value = mic.get_level();
		if(value > 0.0 && value < 120.0){
			blocko_output("noise",value);
		}else{
			Console::error("noise detector error\n");
		}
		break;
	}
}

int refresh_period(uint32_t arr, uint32_t value){
	if(arr > NUMBER_OF_VALUES){	//velicina neexistuje - nemělo by se stát
		to_computer("unexpected value\n");
		return -1;
	}
	if(value < UPDATE_PERIOD_MIN || value > UPDATE_PERIOD_MAX){	//if is between
		to_computer("value %d is invalid\n",value);
		return -2;
	}

	//cancel periodic calls and queue them again with new period
	queue.cancel(update_id[arr]);
	update_id[arr] = queue.call_every(value,send_values,arr);

	//save to flash
	update_period[arr] = value;
	int rc = Flash::write(0, update_period, sizeof(update_period));
	to_computer("values written rc = %d\n",rc);

	if(rc > 0){
		return 0;
	}

	return -3;	//flash write error
}



MESSAGE_INPUT(IN_TimeSettingMessage, STRING, INTEGER, {
	int rc = -4;	//invalid string
	if(strcmp("temperature",arg1) == 0){
		rc = refresh_period(ARR_TEMPERATURE,arg2);
	}else if(strcmp("humidity",arg1) == 0){
		rc = refresh_period(ARR_HUMUDITY,arg2);
	}else if(strcmp("pressure",arg1) == 0){
		rc = refresh_period(ARR_PRESSURE,arg2);
	}else if(strcmp("motion",arg1) == 0){
		rc = refresh_period(ARR_MOTION,arg2);
	}else if(strcmp("co2",arg1) == 0){
		rc = refresh_period(ARR_CO2,arg2);
	}else if(strcmp("light",arg1) == 0){
		rc = refresh_period(ARR_LIGHT,arg2);
	}else if(strcmp("noise",arg1) == 0){
		rc = refresh_period(ARR_NOISE,arg2);
	}else{
		to_computer("invalid string\n");
	}
	if(rc == 0){
		OUT_TimeSettingMessage(arg1,arg2);
	}else{
		OUT_TimeSettingMessage(arg1,rc);
	}
});

void update_lux(){
	static bool first_run = 1;
	if(first_run){
		lux_filtered = ldr.get_lux();
		first_run = 0;
	}
	lux_filtered = ldr.get_lux()*(1-LDR_FILTER_COEFF) + LDR_FILTER_COEFF*lux_filtered;

}

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){
	//Byzance::led_module(false);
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

	queue.call_every(200,update_lux);
	queue.call_every(20,callback(&mic,&NoiseMeter::loop));
	ms.cmd_reset();
	while(!Flash::ready()){
		to_computer("flash not ready\n");
		ThisThread::sleep_for(10);
	}
	to_computer("flash ready\n");

	int rc = 0;
	//read periods
	rc = Flash::read(0, update_period, sizeof(update_period));
	to_computer("values read rc = %d\n",rc);

	//check if periods are expected
	bool set_defaults = false;
	for(uint32_t i = 0; i < NUMBER_OF_VALUES; i++){
		if(update_period[i] < UPDATE_PERIOD_MIN || update_period[i] > UPDATE_PERIOD_MAX){
			to_computer("value %d is invalid\n",update_period[i]);
			set_defaults = true;
			break;
		}
	}
	//if ar least one period is unexpected - set all to default
	if(set_defaults){
		to_computer("setting deafults\n");
		for(uint32_t i = 0; i< NUMBER_OF_VALUES; i++){
			update_period[i] = UPDATE_PERIOD_DEFAULT;
		}
		rc = Flash::write(0, update_period, sizeof(update_period));
		to_computer("values written rc = %d\n",rc);
	}

	//call send_values in given periods
	for(uint32_t i = 0; i< NUMBER_OF_VALUES; i++){
		update_id[i] = queue.call_every(update_period[i],send_values,i);
	}
}

void loop(){

	queue.dispatch_forever();

	ThisThread::sleep_for(500);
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



