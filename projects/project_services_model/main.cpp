// Main library===============================================
#include "byzance.h"
#include <iostream>
// Shield Meteo Libraries=====================================
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "DHT.h"
// Shield RFID Library========================================
#include "MFRC522.h"
// Shield 7Segments LED libraries=============================
#include "TripleSevenSeg.h"
#include "TLC59116.h"
//============================================================


// Shield Meteo Elements=====================================
//initiate I2C for SHT21
I2C i2c(X07,X06);
SHT21 sht(&i2c);
AnalogIn light(X05);
AnalogIn pt1000(X04);
//initiate I2C for MS5637
ms5637 ms(&i2c);
//initiate AM2302 sensor
DHT sensor(X10, AM2302);
#define PT1000_A 3.2    //1+R6/R8
#define PT1000_R 1200    //R4
#define PT1000_K 0.2616828    //umera
#define PT1000_Q -261.12319    //posun po ose y
int rh, temp;
float relHumidity, temperature;

//Shield RFIF Elements=======================================
MFRC522    RfChip(X07, X06, X15);// (SDA,SCL,RST) RST is optional
int rc = 0;

//Declaration of USB mode=====================================
#define BYZANCE_OVER_USB 0
#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif
	uint32_t tmp32 = 0;

//Declaration of inputs and putputs===========================

	DigitalOut P01 ( Y24 );	//LED for sensor IR 1 parking 1
	DigitalOut P02 ( Y22 );	//LED for sensor IR 2 parking 2
	DigitalOut P03 ( Y20 );	//LED for sensor IR 3 parking 3
	DigitalOut P04 ( Y18 );	//LED for sensor IR 4 parking 4
	DigitalOut TC1 ( Y16 );	//LED for sensor IR 5 trash can

	DigitalOut DO1 ( Y14 );	//Output 1 motor DC
	DigitalOut DO2 ( Y16 );	//Output 1 motor DC
	DigitalOut DO3 ( Y18 );	//Output 2 Motor DC
	DigitalIn DI1 ( Y22 );  // Sensor IR
	AnalogOut AO1 ( Y23 );	// LED fading Street Lights 1
	AnalogOut AO2 ( Y25 );	// LED fading Street Lights 2
	PwmOut pwm ( Y26 );		//LED PWM
	InterruptIn button ( Y26 ); //Pushbutton for factory
	DigitalIn motionSensor ( X13 ); //MotionSensor Pin
	InterruptIn modeButton ( Y06 ); //User button in board for program Mode switching
	InterruptIn button2 ( Y15 ); //Button bicycle
	InterruptIn Laser1 ( Y21 ); //Laser detector
	InterruptIn Laser2 ( Y19 ); //Laser detector 2


//Program variables============================================
   int programMode=0; // 0:all connected, 1:RFID and 7Segments, 2 Meteo.
//Street Lights variables
	bool incrementing=true;
	bool personDet = false;
	int secondsToDimm = 30;
	int secondsLeft=0;
	float analogVal = 0.0f;
	Ticker timerSensor;
	bool state_current = false;
	bool state_previous = false;
	bool movementSensorActive=true;

//Bicycle system variables
	int bicycleDetected = 0;
	bool bicycleLocked =false;
	char cardID[15];
	char cardIDLocked[15];
	bool RFIDActive = true;

//Bus wait time Variables
	int secondsTimer = 60;
	int secondsTimerM = 0;
	int secondsTimerS = 0;
	Ticker timer;
	TripleSevenSeg * seven_segment;// Object for LED segment display and LED bargraph
	TLC59116 * pwm_driver;
	bool sevenSegmentsActive = true;

//Laser and conveyor variables
	int numberOfElements=0;
	int factoryOn = 0;


//Laser and emergency stop variables
	int emergencyStop=-1;
	float laserSensorValue=0;
	float laserSensorValueInitial=0;


//Smart Mettering variables
	bool meteoShieldActive = false;


//functions===================================================
void to_computer(const char* format, ...);//to write in console.
void buttonFactoryPressed();// pushbutton to start or stop conveyor pressed
void buttonBicyclePressed();// button detecting a bicycle was pressed
void buttonBicycleReleased();// button detecting a bicycle was released
void checkMotionSensor();// function to check if motion is detected
void laserDetected();//laser was detected
void laserLost();//laser signal was lost
void secondPassed();//Funtion running every secind for the bus waiting time
void personDetected();//Function when movement is detected by sensor
void personNotDetected();//Function when movement is detected by sensor
void changeMode();//function to change between different modes of opperati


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
//Send build info to console or usb
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
//=====

	DO2=0;// Set outputs for motor DC
	DO3=0;// Set outputs for motor DC
	button.rise(&buttonFactoryPressed); //Set function for the interrupt rising edge
	button2.rise(&buttonBicyclePressed); //Set function for the bicycle button 2 rising edge
	button2.fall(&buttonBicycleReleased); //Set function for the bicycle button 2 falling edge
	modeButton.rise(&changeMode); //Set function for modeButton pressed
	Laser1.rise(&laserDetected); //Set function for the laser detection rising edge
	Laser1.fall(&laserLost);//Set function for the laser detection falling edge

	if(meteoShieldActive) ms.cmd_reset();    // reset MS5637

// 7 Segment LED initialization
	if(sevenSegmentsActive){
	 // sSven_segment
	    seven_segment = new TripleSevenSeg();
	    seven_segment->is_initialized();
	    Thread::wait(100);
	    // PWM driver init
	    pwm_driver = new TLC59116();
	    pwm_driver->initialize(X07, X06);     // I2C SDA, I2C SCL
	}
	    timer.attach(&secondPassed, 1);//Bus Timer initialization
//Motion sesnsor function initialization
	    timerSensor.attach(&checkMotionSensor, 0.3);//Bus Timer initialization


// RFID initialization
if(RFIDActive){
	rc = RfChip.PCD_Init();
		if(rc){

		} else {
			to_computer("RFchip init done\n");
			// Get the MFRC522 software version
			uint8_t v = RfChip.PCD_ReadRegister(RfChip.VersionReg);
			to_computer("MFRC522 Software Version: 0x%02X", v);
			if (v == 0x91){
				to_computer(" = v1.0");
			} else if (v == 0x92){
				to_computer(" = v2.0");
			} else {
				to_computer(" (unknown)");
			}
			to_computer("\n");
			// When 0x00 or 0xFF is returned, communication probably failed
			if ((v == 0x00) || (v == 0xFF)) {
				to_computer("WARNING: Communication failure, is the MFRC522 properly connected?");
			}
		}
}
//=======

	#if BYZANCE_OVER_USB
	to_computer("running over USB\n");
	#else
	to_computer("running over SERIAL\n");
	#endif
    to_computer("ip=%s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
			to_computer("uptime=%d\n", tmp32);

}

void loop(){

	to_computer( "SensorAuto:%d" , DI1.read()); //Read digital pin and sending the value trough Serial
	to_computer( ":SensorTrash:%d" , DI1.read()); //Read digital pin and sending the value trough Serial

	if(DI1.read()==1) DO1 = 0; else DO1 = 1 ; // if Sensor detects an object turns the trash led on

    // Shield RFID Function
    if (bicycleDetected==1 && RFIDActive){
     if (RfChip.PICC_IsNewCardPresent()){
        to_computer(":RF:1");
        // Select one of the cards
        if (RfChip.PICC_ReadCardSerial()){
        	// Print Card UID
        	to_computer(":ID:");
        	sprintf(cardID, "");
        	for (uint8_t i = 0; i < RfChip.uid.size; i++){
        		to_computer("%02X", RfChip.uid.uidByte[i]);
        		sprintf(cardID, "%s%02X",cardID, RfChip.uid.uidByte[i]);

        		if(bicycleLocked==false) sprintf(cardIDLocked, "%s%02X",cardIDLocked, RfChip.uid.uidByte[i]);

        		}
        	to_computer(":");
        }
        // Print Card type
        uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
        //to_computer("PICC Type: %s \n\r", RfChip.PICC_GetTypeName(piccType));
        if (bicycleLocked==false) {
        	bicycleLocked=true;
            	 }else if (cardID[0]==cardIDLocked[0]) {bicycleLocked=false; sprintf(cardIDLocked,"");;}
     } else {
         to_computer(":RF:0:ID:0:");
        }
    } else {
    	 RFIDActive ? to_computer(":RF:0:ID:0:") : to_computer(":RF:--:ID:--:");
       }
        //End RFID function

    //Start 7Segments LEd function plus bus Wait time
    if(sevenSegmentsActive) seven_segment->display_number(secondsTimerS,0);// Display time

     to_computer( "ElementsCounted:%d:FactoryState:%d:EmergencyStop:%d:BicycleDetected:%d:BicycleLocked:%d:IDLocked:" , numberOfElements,factoryOn,emergencyStop,bicycleDetected,bicycleLocked);
     to_computer(cardIDLocked);
     sevenSegmentsActive ? to_computer(":busTimerM:%d:busTimerS:%d:",secondsTimerM,secondsTimerS) : to_computer(":busTimerMNOLED:%d:busTimerSNOLED:%d:",secondsTimerM,secondsTimerS) ;

/*//PWM Function option 1
     pwm.period( 0.1f ); // Setting period 4s
     pwm.write( 0.50f ); // 50% duty cycle, relative to the period
     wait ( 10 );
     pwm.period( 0.1f ); // setting the 4s period
     pwm.pulsewidth( 0.05f ); // two second pulse -> equal to 50% duty cycle
*/

/* //PWM Function option 2
    for ( float offset = 0.0 ; offset <= 1 ; offset += 0.05 ) {
    	pwm.write ( 0.005 + offset );
         wait ( 0.10 );
                }
         for ( float offset = 1.0 ; offset >= 0 ; offset -= 0.05 ) {
        pwm.write ( 0.005 + offset );
        wait ( 0.10 );
         }
*/ //End Pwm function


    //Shileld Meteo Function
if(meteoShieldActive){
	float t,p,h;
    //reading data from SHT21
    //temperature and humidity
    t = sht.readTemp();
    h = sht.readHumidity();
    p=-1;
    to_computer("SHTt:%2.2f:SHTp:%2.2f:SHTh:%2.2f:",t,p,h);
    to_computer("SHTlight:%d:",32768-light.read_u16());
    static float filtered=0;
    for(uint8_t i=0; i<16; i++){
    float pom = pt1000.read();
    float r = PT1000_R*(1-4*(pom-0.5)/PT1000_A);
    t=PT1000_K*r+PT1000_Q;
    filtered=t*0.2+filtered*0.8;
    }
    //to_computer("pt1000 tf = %f\n",filtered);
	}else{ to_computer("T:--:P:--:H:--:L:--:");}
 //End Shield Meteo

//Street lights function start
if(movementSensorActive){
	secondsLeft>0 ? analogVal=1 : analogVal=0.7;
    AO1=analogVal;
    to_computer("StreetLSecs:%d:PersonDetected:%d:",secondsLeft,personDet);
}else to_computer("StreetLSecs:0:PersonDetected:--:");
//Street lights function  end
to_computer("LaserInitial:%2.2f:LaserActual:%2.2f",laserSensorValueInitial,laserSensorValue);

to_computer(":programMode:%d:\n",programMode);
	Thread::wait(300);
}


void buttonFactoryPressed(){
	switch(factoryOn){
	case 0: DO3=1;
		break;
	case 1: DO3=1;
		break;
	case 2: DO3=0; numberOfElements=0;
		break;
	default:DO3=0;
	}

	++factoryOn>2 ? factoryOn=0 : 0;

}
void buttonBicyclePressed(){
	bicycleDetected=1;
	secondsTimer=60;




}
void buttonBicycleReleased(){

	bicycleDetected=0;


}

void laserDetected(){

	(factoryOn==1) ? numberOfElements++: 0;
	emergencyStop=-1;


}

void laserLost(){
	(factoryOn==2) ? emergencyStop=1: 0;
	(emergencyStop==1) ? DO3 = 0: 0;

}
void secondPassed(){
	secondsTimer>0 ? secondsTimer-=1: 0;
	secondsTimerM=secondsTimer/60;
	secondsTimerS=(secondsTimer%60);

	secondsLeft>0 ? secondsLeft-=1: personDet=false;
	personDet ? secondsLeft=secondsToDimm: 0;
}
void checkMotionSensor(){
	state_current = motionSensor.read ();
	    if (state_current != state_previous) {
	        if (state_current) {
	        	personDetected();
	        } else {
	        	personNotDetected();
	        }
	        state_previous = state_current;
	    }

}

void changeMode(){

			programMode<3 ? programMode++ : programMode=0;
			switch(programMode){
			case 0:
				RFIDActive = true;
				movementSensorActive = false;
				sevenSegmentsActive = false;
				meteoShieldActive =true;
				break;
			case 1:
				RFIDActive = true;
				movementSensorActive = false;
				sevenSegmentsActive = true;
				meteoShieldActive =false;
				break;
			case 2:
				RFIDActive = false;
				movementSensorActive = false;
				sevenSegmentsActive = false;
				meteoShieldActive =true;
				break;
			case 3:
				RFIDActive = false;
				movementSensorActive = true;
				sevenSegmentsActive = false;
				meteoShieldActive =false;
				break;
			default:
				break;
			}
			init();



}
void personDetected(){
	personDet=true;
	secondsLeft=secondsToDimm;
	}
void personNotDetected(){
	personDet=false;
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



