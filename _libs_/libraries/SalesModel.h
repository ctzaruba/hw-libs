/*
 * SalesModel.h
 *
 *  Created on: Aug 2, 2018
 *      Author: andressosa
 */

#include <mbed.h>
// Shield Meteo Libraries=====================================
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "DHT.h"
// Shield RFID Library========================================
#include "MFRC522.h"
// Shield 7Segments LED libraries=============================
#include "TripleSevenSeg.h"
#include "TLC59116.h"
// LCD Libraries==============================================
#include "ST7565.h"
// I2C Expander Libraries=====================================
#include "TCA6424A.h"
//============================================================

#ifndef SALESMODEL_H_
#define SALESMODEL_H_

class SalesModel {
public:
	SalesModel(int a, PinName sda=X07, PinName scl=X06,
			PinName light=X05, PinName M1S=Y07, PinName Buzzer=Y06,
			PinName M2S=Y05, PinName button=Y26, PinName AO1=Y23,
			PinName AO2=Y25, PinName motion=X13, PinName busSens=Y19,
			PinName safetySens=Y17);

	virtual ~SalesModel();
	bool readAllSensors();
	bool updateLeds();
	bool updateBusMovement();
	bool updateFactoryMovement();
	bool checkBikeParkingSystem();
	bool updateSevenSegmentsShield();
	bool readMeteoShield();
	bool updateStreetLights();


private:
//Meteo Shield
	I2C			_i2c;
	SHT21 		_sht;
	AnalogIn 	_light;
	ms5637 		_ms;
	int 		_rh, _temp;
	float 		_relHumidity, _temperature;

//Shield RFID Elements=======================================
	MFRC522    	_RfChip;
	int 		_rc;
//Declaration of inputs and putputs===========================

	PwmOut 	   	_M1S;	// Speed control motor factory
	PwmOut 	   	_Buzzer;	// Speed control motor factory
	DigitalOut 	_M2S;	//Speed control motor bus

	DigitalIn 	_button; //Pushbutton for factory

	AnalogOut 	_AO1;	// LED fading Street Lights 1
	AnalogOut 	_AO2;	// LED fading Street Lights 2

	DigitalIn 	_motion; //MotionSensor Pinea

	InterruptIn _busSens; //Laser sensor 1
	InterruptIn _safetySens; //Laser sensor 2
//I2C Expander variables=======================================

	TCA6424A* 	expander[2];
	uint8_t 	dirs[3];

//Program variables============================================
	int secondsRunning = 0;
	int suitcaseOn=false;

//Parking variables
	bool Parking1 = false;
	bool Parking2 = false;
	bool Parking3 = false;
	bool Parking4 = false;

	bool Parking1Last = false;
	bool Parking2Last = false;
	bool Parking3Last = false;
	bool Parking4Last = false;
//Trash variables
	bool trashEmpty = false;
	bool trashEmptyLast =false;
//Street Lights variables
	bool personDet = false;
	int secondsToDimm = 10;
	int secondsLeftToDimm=0;
	float lightValue = 0.0f;
	Ticker timerSensor;
	bool state_current = false;
	bool state_previous = false;

//Bicycle system variables
	bool bicyclePark; //Button bicycle parking 2
	bool bicyclePark2; //Button bicycle parking 2
	bool bicycleParkLast; //Button bicycle parking 2
	bool bicyclePark2Last; //Button bicycle parking 2
	bool bicycleLocked =false;
	bool bicycleLocked2 =false;
	char cardID[15];
	char cardID2[15];
	char cardIDLocked[15];
	char cardIDLocked2[15];
	int secondsLocked1=6;
	int secondsLocked2=6;

//Bus wait time Variables
	bool busSensor1=0;	//Bus detection
	bool busWaiting=0;
	bool busWaiting2=0;
	int secondsWaiting=0;
	int secondsMoving=0;
	int busStop=0;
	int secondsTimer = 13;
	int secondsTimerM = 0;
	int secondsTimerS = 0;
	Ticker timer;
	TripleSevenSeg * seven_segment;// Object for LED segment display and LED bargraph
	TLC59116 * pwm_driver;

//Laser and conveyor variables
	int cyclesMotorControl=0;
	Ticker factoryMotorControlTimer;
	int numberOfElements=0;
	int productSens=0;
	int productPassing=0;
	int factoryOn = 0;
	int buttonPressed=false;
	int bossArrived=false;


//Laser and emergency stop variables
	int emergencyStop=-1;//-1 not activated -  1 activated
	Ticker tmrFactoryButton;
	Ticker emergencySoundTimer;
	bool beepOn=false;
	int beepCount=0;



//Smart Mettering variables
	bool meteoShieldActive = true;
	int p=0,h=0,l=0;
	int t=0;

//LCD declaration
	ST7565 *glcd;
	ST7565 *glcd2;
	Ticker lcdUpdate;
	int framesBlinkingBus=0;
	int framesConveyor=0;
	int busBlink=1;
	int conveyorStatus=0;
	int conveyorPos=0;
	int conveyorSpeed=0;
	int busPosX=0;
	int busPosY=0;

	char str1[22];
	char str2[22];
	char str3[22];
	char str4[22];
	char str5[22];
	char str6[22];
	char str7[22];
	char str8[22];

//functions===================================================
	void buttonFactoryPressed();// pushbutton to start or stop conveyor pressed
	void checkSensors();// function to check all digital sensors
	void laserDetected();//laser was detected
	void laserLost();//laser signal was lost
	void laserSafetyDetected();//laser was detected
	void laserSafetyLost();//laser signal was lost
	void secondPassed();//Funtion running every secind for the bus waiting time
	void personDetected();//Function when movement is detected by sensor
	void personNotDetected();//Function when movement is detected by sensor
	void testProgram();//function testing inputs and outputs
	void checkFactoryButton();// function to check if factory button is pressed
	void updateLCD();// function to update the lcd content
	void factoryMotorControl();//function to control the factory motor speed
	void emergencySound();//function to control the factory motor speed
	void beepSound(float frec);

};

#endif /* SALESMODEL_H_ */
