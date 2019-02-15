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
// LCD Libraries==============================================
#include "ST7565.h"
// I2C Expander Libraries=====================================
#include "TCA6424A.h"
//============================================================


#define USE_LCD				1
#define USE_FACTORY			1
#define USE_PARKING			1
#define USE_BUS				1
#define USE_RFID			1
#define USE_METEO			1
#define USE_STREET_LIGHTS	1
#define USE_BUZZER			1
#define BYZANCE_OVER_USB 	0


//functions===================================================
void to_computer(const char* format, ...);//to write in console.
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
void bikeBlink();// function to blink the led of the bike parking
void beepSound(float frec);

//Declaration of USB mode=====================================
#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif
	uint32_t tmp32 = 0;


#if USE_METEO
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
#endif

//Shield RFID Elements=======================================
#if USE_RFID
MFRC522    RfChip(X07, X06);// (SDA,SCL,RST) RST is optional
int rc = 0;
#endif


//Declaration of inputs and putputs===========================
#if USE_FACTORY
	DigitalOut     M2S ( Y05 );	//Speed control motor Factory
    InterruptIn safetySensor ( Y17 ); //Laser sensor 2

	DigitalIn button (Y26 ); //Pushbutton for factory
#endif
#if USE_BUZZER
	PwmOut 	   Buzzer ( Y06 );	// Speed control motor factory
#endif
#if USE_STREET_LIGHTS
	AnalogOut AO1 ( Y23 );	// LED fading Street Lights 1
	AnalogOut AO2 ( Y25 );	// LED fading Street Lights 2

	DigitalIn motionSensor ( X13 ); //MotionSensor Pinea
#endif
#if USE_BUS
	InterruptIn busSens ( Y19 ); //Laser sensor 1
    PwmOut 	   M1S ( Y07 );	// Speed control motor bus
#endif

//I2C Expander variables=======================================

TCA6424A* expander[2];
uint8_t dirs[3];

//Program variables============================================
int secondsRunning = 0;
int suitcaseOn=false;

#if USE_PARKING

//Parking variables
 bool Parking1 = false;
 bool Parking2 = false;
 bool Parking3 = false;
 bool Parking4 = false;

   	 bool Parking1Last = false;
     bool Parking2Last = false;
     bool Parking3Last = false;
     bool Parking4Last = false;

     DIGITAL_OUTPUT(Parking1Blocko);
     DIGITAL_OUTPUT(Parking2Blocko);
     DIGITAL_OUTPUT(Parking3Blocko);
     DIGITAL_OUTPUT(Parking4Blocko);


//Trash variables
   bool trashEmpty = false;
   bool trashEmptyLast =false;
   DIGITAL_OUTPUT(trashCanState);

	Ticker timerSensor;

#endif

#if USE_STREET_LIGHTS
//Street Lights variables
	bool personDet = false;
	int secondsToDimm = 10;
	int secondsLeftToDimm=0;
	float lightValue = 0.0f;
	bool state_current = false;
	bool state_previous = false;
	DIGITAL_OUTPUT(personDetectedBlocko);
#endif

#if USE_RFID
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
	int secondsBlinking=0;
	int secondsBlinking2=0;
	bool bikeBlinking=false;
	bool bikeBlinking2=false;
	int blinkingFrames=0;
	bool blinkingSt=0;
	bool blinkingSt2=0;
	DIGITAL_OUTPUT(Bike1Detected);
	DIGITAL_OUTPUT(Bike2Detected);
	DIGITAL_OUTPUT(Bike1Locked);
	DIGITAL_OUTPUT(Bike2Locked);
#endif

#if USE_BUS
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
	MESSAGE_OUTPUT(secodsForBusBlocko, STRING);
	DIGITAL_OUTPUT(BusRunning);
	int busPosX=0;
	int busPosY=0;
	DIGITAL_INPUT(busButtonBlocko, {M1S.write( 0.3f );});
#endif
#if USE_FACTORY
//Laser and conveyor variables
	int cyclesMotorControl=0;
	Ticker factoryMotorControlTimer;
	int numberOfElements=0;
	int productSens=0;
	int productPassing=0;
	int factoryOn = 0;
	int buttonPressed=false;
	int bossArrived=false;
	DIGITAL_OUTPUT(factoryOnBlocko);
	ANALOG_OUTPUT(numberOfElementsBlocko);
	ANALOG_OUTPUT(productionSpeed);




//Laser and emergency stop variables
	int emergencyStop=-1;//-1 not activated -  1 activated
	Ticker tmrFactoryButton;
	Ticker emergencySoundTimer;
	bool beepOn=false;
	int beepCount=0;
	bool extBattMode=false;
	int secondsButtonPressed=0;
	DIGITAL_OUTPUT(emergencyStopBlocko);
	DIGITAL_INPUT(factoryButtonBlocko, {buttonFactoryPressed();});
#endif

#if USE_METEO
//Smart Mettering variables
	bool meteoShieldActive = true;
	int p=0,h=0,l=0;
	int t=0;
	ANALOG_OUTPUT(tempBlocko);
	ANALOG_OUTPUT(HumidBlocko);
	ANALOG_OUTPUT(lightBlocko);
	ANALOG_OUTPUT(tankLevel);
	ANALOG_OUTPUT(energyConsumption);
#endif

#if USE_LCD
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

	char str1[22];
	char str2[22];
	char str3[22];
	char str4[22];
	char str5[22];
	char str6[22];
	char str7[22];
	char str8[22];

#endif


void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	expander[0] = new TCA6424A(TCA6424A_ADDRESS_ADDR_LOW);

}



void init(){
//Send build info to console or usb
	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));
 //=====
#if USE_BUS

	//button.rise(&buttonFactoryPressed); //Set function for the interrupt rising edge
	busSens.rise(&laserDetected); //Set function for the counting laser detection rising edge
	busSens.fall(&laserLost);//Set function for the counting laser detection falling edge
	if(meteoShieldActive) ms.cmd_reset();    // reset MS5637

// 7 Segment LED initialization
	 // sSven_segment
	    seven_segment = new TripleSevenSeg();
	    seven_segment->is_initialized();
	    ThisThread::sleep_for(100);
	    // PWM driver init
	    pwm_driver = new TLC59116();
	    pwm_driver->initialize(X07, X06);     // I2C SDA, I2C SCL

	    timer.attach(&secondPassed, 1);//Bus Timer initialization


	    		M1S.period( 0.05f ); // Setting period 0.1s
	    		 M1S.write( 0.3f );



#endif

	//I2C Expander initialization
		dirs[0] = 0b00000000;
		dirs[1] = 0b11000000;
		dirs[2] = 0b11110111;
		expander[0]->initialize(Y20, Y21);
		expander[0]->setAllDirection(dirs);
		to_computer("I2C initizallized\n");

	//=======
#if USE_RFID
		// RFID initialization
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
		//=======
#endif

#if USE_LCD

//LCD initialization
	PinName MOSI = X14;
	PinName MISO = X12;// not used
	PinName CLK = X10;
	PinName A0 = X03;
	PinName RST = X01;
	PinName CS = X15;
	PinName CS2 = X02;

	//New display instance -  MOSI MISO SCLK A0 RST CS
	glcd = new ST7565(MOSI, MISO, CLK, A0, RST, CS);
	glcd2 = new ST7565(MOSI, MISO, CLK, A0, RST, CS2);
    // Init display
	if (glcd->begin()){
		while(1) {
			to_computer("LCD1 ERROR\n");
			ThisThread::sleep_for(1000);
		}
	}
	if (glcd2->begin()){
		while(1) {
		to_computer("LCD2 ERROR\n");
		ThisThread::sleep_for(1000);
		}
	}
	glcd->selectDisplayTipe(2);
    glcd2->selectDisplayTipe(2);
    // Display grafical memory
    glcd->display();
    glcd2->display();
	testProgram();
	ThisThread::sleep_for(1000);
	//LCD Update
	//lcdUpdate.attach(&updateLCD, 1);// LCD update Timer inizialization*/
//=======
#endif

//chceck sensors functions
#if USE_PARKING
	   //timerSensor.attach(&checkSensors, 0.3);//motion sensor Timer initialization
#endif
#if USE_FACTORY
		M2S=0;// Set outputs for motor DC2
	   safetySensor.rise(&laserSafetyDetected); //Set function for the safety laser detection rising edge
	   	safetySensor.fall(&laserSafetyLost);//Set function for the safety laser detection falling edge
	   tmrFactoryButton.attach(&checkFactoryButton, 0.05); // check factory button
	   factoryMotorControlTimer.attach(&factoryMotorControl, 0.1);//factory motor control
	   emergencySoundTimer.attach(&emergencySound, 0.1);//factory motor control
#endif
//=====

			//testProgram();


}

void loop(){
#if USE_PARKING
//Read all sensors
        Parking1=expander[0]->readPin(20);
		Parking2=expander[0]->readPin(21);
	    Parking3=expander[0]->readPin(22);
		Parking4=expander[0]->readPin(23);

		if(Parking1!=Parking1Last || Parking2!=Parking2Last || Parking3!=Parking3Last|| Parking4!=Parking4Last ){
				beepSound(0.0008);
				Parking1Last=Parking1; Parking2Last=Parking2; Parking3Last=Parking3; Parking4Last=Parking4;
				}

		trashEmpty=!expander[0]->readPin(14);
		to_computer("Trash: %d\n",trashEmpty);

		if(trashEmpty!=trashEmptyLast){beepSound(0.0009); trashEmptyLast=trashEmpty;}

#endif
#if USE_RFID
		bicyclePark= !expander[0]->readPin(18);
		bicyclePark2= !expander[0]->readPin(17);
		if(bicyclePark!=bicycleParkLast || bicyclePark2!=bicyclePark2Last ){
				beepSound(0.0009);
				bicycleParkLast=bicyclePark ; bicyclePark2Last=bicyclePark2 ;

				}
#endif

#if USE_FACTORY
		productSens=!expander[0]->readPin(15);
		if(productSens){
			if((factoryOn==1 || factoryOn==2) && productPassing==0){ numberOfElements++; productPassing=1;}
		}else{productPassing=0;}
#endif


#if USE_PARKING

//turn Leds depending on read values
    if(Parking1==1){expander[0]->writePin(0,1); expander[0]->writePin(2,0);}
	else {expander[0]->writePin(0,0); expander[0]->writePin(2,1);} // Parking spot 1
	if(Parking2==1){expander[0]->writePin(1,1); expander[0]->writePin(3,0);}
	else {expander[0]->writePin(1,0); expander[0]->writePin(3,1);} // Parking spot 2
	if(Parking3==1){expander[0]->writePin(4,1); expander[0]->writePin(6,0);}
	else {expander[0]->writePin(4,0); expander[0]->writePin(6,1);} // Parking spot 3
	if(Parking4==1){expander[0]->writePin(5,1); expander[0]->writePin(7,0);}
	else {expander[0]->writePin(5,0); expander[0]->writePin(7,1);} // Parking spot 4

	if(trashEmpty==1){expander[0]->writePin(13,1);}
		else {expander[0]->writePin(13,0);} //Trash led

#endif
#if USE_RFID
	if(bicyclePark==1){bikeBlinking=true;}
	if(bikeBlinking==false && bicycleLocked==false){expander[0]->writePin(9,0);}
	if(bikeBlinking==false && bicycleLocked==true){expander[0]->writePin(9,1);}
	if(bicyclePark2==1){bikeBlinking2=true;}
	if(bikeBlinking2==false && bicycleLocked2==false){expander[0]->writePin(8,0);}
	if(bikeBlinking2==false && bicycleLocked2==true){expander[0]->writePin(8,1);}
	if((secondsBlinking>0 && secondsBlinking<6) || (secondsBlinking2>0 && secondsBlinking2<6)){bikeBlink();}
#endif
#if USE_FACTORY

	if(emergencyStop>-1){expander[0]->writePin(10,1);}
		else {expander[0]->writePin(10,0);} //Emergency leds

	switch(factoryOn){
			case 0:expander[0]->writePin(11,0); break;
			case 1:expander[0]->writePin(11,1); expander[0]->writePin(10,0);
			if(emergencyStop==0) {emergencyStop=-1;}
			break;
			case 2:expander[0]->writePin(11,1);
			break;
			default:
				break;
			}
#endif
#if USE_BUS
	if(busWaiting || factoryOn==1 || factoryOn==2 ) expander[0]->writePin(12,0);
	else expander[0]->writePin(12,1);



#endif
#if USE_RFID
    // Shield RFID Function
    if (bikeBlinking==true && secondsLocked1>5){
    	to_computer("Bike 1 ");
     if (RfChip.PICC_IsNewCardPresent()){
        // Select one of the cards
        if (RfChip.PICC_ReadCardSerial()){
        	// Print Card UID
        	to_computer(":ID:");
        	sprintf(cardID, "");
        	for (uint8_t i = 0; i < RfChip.uid.size; i++){
        		sprintf(cardID, "%s%02X",cardID, RfChip.uid.uidByte[i]);
                if(bicycleLocked==false) sprintf(cardIDLocked, "%s%02X",cardIDLocked, RfChip.uid.uidByte[i]);

                }

        }
        // Print Card type
        uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
        bool cardAccepted=true;
        for (int i = 0; i < 15; i++){if(cardID[i]!=cardIDLocked[i]) cardAccepted=false;}
        if (bikeBlinking==true && bicycleLocked==false) {bicycleLocked=true; secondsLocked1=0; beepSound(0.0002); bikeBlinking=false; expander[0]->writePin(9,1);}
        else if (bikeBlinking==1 && bicycleLocked==true && cardAccepted) {bicycleLocked=false; sprintf(cardIDLocked,"");beepSound(0.0002); expander[0]->writePin(9,0);}
        else if(bikeBlinking==1 && bicycleLocked==true && cardAccepted==false){beepSound(0.0009);beepSound(0.0009);}

        to_computer(" IDfound:%s IDlocked:%s locked:%d: \n", cardID, cardIDLocked, bicycleLocked);

     }
     else{to_computer("NO card");}
    }

    if (bikeBlinking2==true && secondsLocked2>5){
         if (RfChip.PICC_IsNewCardPresent()){
            // Select one of the cards
            if (RfChip.PICC_ReadCardSerial()){
            	// Print Card UID
            	to_computer(":ID:");
            	sprintf(cardID, "");
            	for (uint8_t i = 0; i < RfChip.uid.size; i++){
            		sprintf(cardID, "%s%02X",cardID, RfChip.uid.uidByte[i]);
            		if(bicycleLocked2==false) sprintf(cardIDLocked2, "%s%02X",cardIDLocked2, RfChip.uid.uidByte[i]);
            		        		}

            }
            bool cardAccepted=true;
            for (int i = 0; i < 15; i++){if(cardID[i]!=cardIDLocked2[i]) cardAccepted=false;}
            if (bikeBlinking2==true && bicycleLocked2==false) {bicycleLocked2=true; secondsLocked2=0; beepSound(0.0002); bikeBlinking2=false; expander[0]->writePin(8,1);}
            else if (bikeBlinking2==1 && bicycleLocked2==true && cardAccepted) {bicycleLocked2=false; sprintf(cardIDLocked2,""); beepSound(0.0002); expander[0]->writePin(8,0);}
            else if(bikeBlinking2==1 && bicycleLocked2==true && cardAccepted==false){beepSound(0.0009);beepSound(0.0009);}
         }
        }

#endif







        //End RFID function
#if USE_BUS
    //Start 7Segments LEd function plus bus Wait time
    seven_segment->display_number(secondsTimerS,0);// Display time left for bus
#endif
#if USE_METEO
    //Shileld Meteo Function
    //reading data from SHT21
    //temperature and humidity
    t = sht.readTemp();
    h = sht.readHumidity();
    p=-1;
    l=(32768-light.read_u16())/1000;
 //End Shield Meteo

//Street lights function start
	secondsLeftToDimm>0 ? lightValue=1 : lightValue=0.8;
    AO1=lightValue;
    AO2=lightValue;

 //sendData to pc
 //to_computer("P1:%d:P2:%d:P3:%d:P4:%d:B1:%d:B2:%d:Bikelocked1:%d:Bikelocked2:%d:NFCID1:%s:NFCID2:%s:BustTime:%d:BusPosX:%d:BusPosY:%d:LightsTime:%d:personDetected:%d:TrashCan:%d:FactoryState:%d:Nproducts:%d:Light:%d:Temperature:%d:Humidity:%d:EmergencyStop:%d:\n",Parking1,Parking2,Parking3,Parking4,bicyclePark,bicyclePark2,bicycleLocked,bicycleLocked2,cardID,cardID2,secondsTimerS,busPosX,busPosY,secondsLeftToDimm,personDet,trashEmpty,factoryOn,numberOfElements,l,t,h,emergencyStop);
#endif
    checkSensors();
    updateLCD();
ThisThread::sleep_for(50);
}

#if USE_FACTORY
void buttonFactoryPressed(){
	factoryOn++;
	factoryOn>2 ? factoryOn=0 : 0;
	if (suitcaseOn==false){suitcaseOn=true;  beepSound(0.0001);}
}


void laserSafetyDetected(){

	emergencyStop==1 ? emergencyStop=0:0;
}

void laserSafetyLost(){
	if(factoryOn==1 || factoryOn==2){
		emergencyStop=1;
	    factoryOn=0;


	}
}

void checkFactoryButton(){

	if (button.read()==0){
		if (buttonPressed==false){
			buttonFactoryPressed();
			buttonPressed=true;
		}

	}else{
		buttonPressed=false;

	}

}

void factoryMotorControl(){
	switch(factoryOn){
			case 0: M2S=0; break;
			case 1:
			if(cyclesMotorControl==0) {M2S=0;}
			if(cyclesMotorControl>8) { M2S=1; cyclesMotorControl=-1;}

			break;
			case 2:
				if(cyclesMotorControl==0) {M2S=0;}
				if(cyclesMotorControl>4) {M2S=1; cyclesMotorControl=-1;}
			break;
			default:;
			}
	cyclesMotorControl++;

}

void emergencySound(){
	 beepCount++;
if(emergencyStop!=-1){
		 if(!beepOn && beepCount<6) {Buzzer.write( 0.5f ); beepOn=true;}
		 else {Buzzer.write( 0.0f ); beepOn=false;}

		if (beepCount>30){beepCount=0;}
}
}
#endif
void secondPassed(){
#if USE_BUS
	secondsRunning++;
	secondsTimer>0 ? secondsTimer--: 0;
	secondsTimerM=secondsTimer/60;
	secondsTimerS=(secondsTimer%60);
	if (busWaiting) secondsWaiting++;
	if (secondsWaiting==5) {secondsWaiting=0; busWaiting=false; busStop=!busStop; secondsMoving=0;}

	if((busSensor1==1 && busStop==0) || (busWaiting==1 && busStop==0)){busPosY=12;busPosX=0;secondsTimer=0;busSensor1=0; }
	else if((busSensor1==1 && busStop==1) || (busWaiting==1 && busStop==1)) {busPosY=2;busPosX=1;busSensor1=0;}
	else if(busPosY+2>14 && busPosX==0 && busStop==1) {busPosX++; secondsMoving++;}
	else if(busPosX==1 && busPosY-2>-1){ busPosY-=2;secondsMoving++;}
	else if(busPosX==0 && busPosY<14){ busPosY+=2;secondsMoving++;}
	else if(busPosY-2<0 && busPosX==1 && busStop==0) {busPosX=0;secondsMoving++;}
	if(busWaiting==0 && secondsMoving==1 && busPosY>10) secondsTimer=12;
#endif
#if USE_STREET_LIGHTS
	secondsLeftToDimm>0 ? secondsLeftToDimm-=1: personDet=false;
	personDet ? secondsLeftToDimm=secondsToDimm: 0;
#endif
#if USE_RFID
	if (bicycleLocked){secondsLocked1++;}
	if (bicycleLocked2){secondsLocked2++;}
	if(bikeBlinking==true){secondsBlinking++;}
	if(bikeBlinking2==true){secondsBlinking2++;}
	if(secondsBlinking>5){secondsBlinking=0; bikeBlinking=false;}
	if(secondsBlinking2>5){secondsBlinking2=0; bikeBlinking2=false;}
#endif
#if USE_FACTORY
	if (buttonPressed){secondsButtonPressed++;}
	else{secondsButtonPressed=0;}

	if(secondsButtonPressed>9){extBattMode= !extBattMode; secondsButtonPressed=0;}
#endif
}

#if USE_PARKING

void checkSensors(){

	state_current = motionSensor.read();
	    if (state_current != state_previous) {
	        if (state_current) {
	        	personDetected();
	        } else {
	        	personNotDetected();
	        }
	        state_previous = state_current;
	    }



	   l=(32768-light.read_u16())/1000;

}
#endif
#if USE_STREET_LIGHTS
void personDetected(){
	personDet=true;
	secondsLeftToDimm=secondsToDimm;
	}
void personNotDetected(){
	personDet=false;

	}
#endif
#if USE_LCD
void updateLCD(){
	framesBlinkingBus++;
		framesBlinkingBus>5 && framesBlinkingBus<10 ? busBlink=1:busBlink=0;
		framesBlinkingBus>10? framesBlinkingBus=0:0;

		framesConveyor++;
		if(framesConveyor>3){ conveyorStatus++; framesConveyor=0;}
		conveyorStatus>4? conveyorStatus=0:0;

		char trashDesc[5];
		if(!trashEmpty) sprintf(trashDesc,"Empty"); else sprintf(trashDesc,"Full");
			sprintf(str1," Smart City          ");
			sprintf(str2,"   1    Bus    Lights");
			if(secondsLeftToDimm>0)
			sprintf(str3,"   2           IIIIII");
			else
			sprintf(str3,"   2           II    ");
			sprintf(str4,"   3           t:%d",secondsLeftToDimm);
			sprintf(str5,"   4                 ");
			sprintf(str6,"                     ");
			sprintf(str7,"   1          Trash: ");
			if(secondsTimerS>9)
			sprintf(str8,"   2    %d:%d  %s  ",secondsTimerM,secondsTimerS,trashDesc);
			else
			sprintf(str8,"   2    %d:0%d  %s  ",secondsTimerM,secondsTimerS,trashDesc);

			glcd->resumeConnection();
			glcd->clear();
			glcd->drawstring(0,0,str1);
			glcd->drawline(0, 7, 127, 7, 1);
			//Text
			glcd->drawstring(0,1,str2);
			glcd->drawstring(0,2,str3);
			glcd->drawstring(0,3,str4);
			glcd->drawstring(0,4,str5);
			glcd->drawstring(0,5,str6);
			glcd->drawstring(0,6,str7);
			glcd->drawstring(0,7,str8);


			//Parking circles
			if (Parking1) glcd->drawcircle(3, 12, 3, 1); else  glcd->fillcircle(3, 12, 3, 1);
			if (Parking2) glcd->drawcircle(3, 20, 3, 1); else glcd->fillcircle(3, 20, 3, 1);
			if (Parking3) glcd->drawcircle(3, 28, 3, 1); else glcd->fillcircle(3, 28, 3, 1);
			if (Parking4) glcd->drawcircle(3, 36, 3, 1); else glcd->fillcircle(3, 36, 3, 1);
			if (!bicyclePark) {glcd->drawcircle(3, 52, 3, 1);}else {glcd->fillcircle(3, 52, 3, 1); }
			if (!bicyclePark2) {glcd->drawcircle(3, 60, 3, 1);}else {glcd->fillcircle(3, 60, 3, 1);}
			glcd->display();
			//bike cards

			if (bicycleLocked) {glcd->drawrect(24, 48, 7, 7, 1); glcd->setpixel(27, 51, 1);}
			if (bicycleLocked2) {glcd->drawrect(24, 56, 7, 7, 1); glcd->setpixel(27, 59, 1); }
			//Bikes
			for(int i=0;i<2;i++){
			glcd->fillrect(9, 52+i*8, 3, 3, 1); glcd->fillrect(14, 52+i*8, 3, 3, 1);glcd->drawline(11, 53+i*8, 15, 53+i*8, 1);
					glcd->drawline(15, 53+i*8, 15, 48+i*8, 1); glcd->drawline(14, 48+i*8, 16, 48+i*8, 1);glcd->drawline(13, 53+i*8, 13, 51+i*8, 1);
					glcd->drawline(12, 51+i*8, 13, 51+i*8, 1);}
			//Cars
			for(int i=0;i<4;i++){

			glcd->fillrect(9, 37-i*8, 3, 3, 1); glcd->fillrect(13, 37-i*8, 3, 3, 1);glcd->drawline(11, 38-i*8, 16, 38-i*8, 1);
					glcd->drawline(16, 38-i*8, 16, 35-i*8, 1); glcd->drawline(13,35-i*8, 16, 35-i*8, 1);glcd->drawline(13, 35-i*8, 13, 33-i*8, 1);
					glcd->drawline(13, 33-i*8, 8, 33-i*8, 1); glcd->drawline(8, 33-i*8, 8, 37-i*8, 1);}


			glcd->drawrect(90, 16, 35, 7, 1);
			//street
			glcd->fillrect(48, 16, 23, 38, 1);
			glcd->drawline(59, 16, 59, 54, 0);
			glcd->drawrect(44, 40, 4, 14, 1);
			for(int i=0;i<6;i++){glcd->drawline(53, 17+(i*6), 53, 20+(i*6), 0);}
			for(int i=0;i<6;i++){glcd->drawline(65, 17+(i*6), 65, 20+(i*6), 0);}
			//movement indicator
			if (personDet){
			glcd->drawcircle(86+35, 11+15, 2, 1);
			glcd->drawline(86+35, 13+15, 86+35, 18+15, 1);
			glcd->drawline(84+35, 15+15, 88+35, 15+15, 1);}
			//light box:
			glcd->drawrect(90, 16, 35, 7, 1);
			//trash:
			if (trashEmpty==0) glcd->drawcircle(120, 58, 5, 1); else glcd->fillcircle(120, 58, 5, 1);
		    //Bus blinking
			if (busBlink) glcd->drawrect(50+busPosX*12, 18+busPosY*2, 7, 9, 0); else glcd->fillrect(50+busPosX*12, 18+busPosY*2, 7, 9, 0);
			glcd->display();
			glcd->pauseConnection();




			glcd2->resumeConnection();
				if (factoryOn==1 || factoryOn==2)
				sprintf(str1,"Smart Factory    ON");
				else
				sprintf(str1,"Smart Factory   OFF");
				if (factoryOn==1){
				sprintf(str2,"Speed: 50      ");conveyorSpeed=3;}
				else if (factoryOn==2){
				sprintf(str2,"Speed :100     ");
				conveyorSpeed=5;}
				else{
				sprintf(str2,"Speed:0        ");conveyorSpeed=0;}
				sprintf(str3,"#Prod:%d       ",numberOfElements);
				sprintf(str4,"                    ");
				if (emergencyStop>=0) sprintf(str5,"           STOP     "); else sprintf(str5,"                    ");
				if(l>9)
				sprintf(str6,"Light:%d            ",l);
				else
				sprintf(str6,"Light:0%d           ",l);
				sprintf(str7,"Temp :%d            ",t);
				sprintf(str8,"Humid:%d     E  T   ",h);
				glcd2->clear();
				glcd2->drawstring(0,0,str1);
				glcd2->drawline(0, 7, 127, 7, 1);
				glcd2->drawstring(0,1,str2);
				glcd2->drawstring(0,2,str3);
				glcd2->drawstring(0,3,str4);
				glcd2->drawstring(0,4,str5);
				glcd2->drawstring(0,5,str6);
				glcd2->drawstring(0,6,str7);
				glcd2->drawstring(0,7,str8);

				//production band
				glcd2->fillrect(92+17, 10, 12, 54, 1);
				if(-14+conveyorStatus*conveyorSpeed>0)
				glcd2->drawrect(96+17, -14+conveyorStatus*conveyorSpeed, 4, 4, 0);
				if(-2+conveyorStatus*conveyorSpeed>0)
				glcd2->drawrect(96+17, -2+conveyorStatus*conveyorSpeed, 4, 4, 0);
				glcd2->drawrect(96+17, 10+conveyorStatus*conveyorSpeed, 4, 4, 0);
				glcd2->drawrect(96+17, 22+conveyorStatus*conveyorSpeed, 4, 4, 0);
				glcd2->drawrect(96+17, 34+conveyorStatus*conveyorSpeed, 4, 4, 0);
				glcd2->drawrect(96+17, 46+conveyorStatus*conveyorSpeed, 4, 4, 0);
				glcd2->drawrect(96+17, 58+conveyorStatus*conveyorSpeed, 4, 4, 0);
				//Smart Mettering
				glcd2->drawcircle(98, 58, 5, 1);
				glcd2->drawcircle(80, 58, 5, 1);
				if(factoryOn==0) glcd2->fillrect(77, 41, 7, 10, 1);
				if(factoryOn==1) glcd2->fillrect(77, 25, 7, 26, 1);
				if(factoryOn==2) glcd2->fillrect(77, 10, 7, 41, 1);

				glcd2->fillrect(95, 23, 7, 28, 1);

				//Emergency stop
				if (emergencyStop>=0) {
					glcd2->fillcircle(77, 35, 20, 0);
					glcd2->drawstring(0,4,str5);
					glcd2->drawcircle(77, 35, 20, 1);
				}




				glcd2->display();
				glcd2->pauseConnection();







}
#endif
#if USE_BUS
void laserDetected(){

	if(busSensor1==0 && secondsMoving>2 ) {
	busSensor1=busSens;
	busWaiting=true;}

}
void laserLost(){



}

#endif

#if USE_BUZZER
void testProgram(){

	expander[0]->writePin(0,1);
	expander[0]->writePin(2,1);
	expander[0]->writePin(4,1);
	expander[0]->writePin(6,1);
	expander[0]->writePin(8,0);
	expander[0]->writePin(9,0);
	expander[0]->writePin(13,0);
	expander[0]->writePin(10,0);

	ThisThread::sleep_for(1000);
	expander[0]->writePin(0,0);
	expander[0]->writePin(2,0);
	expander[0]->writePin(4,0);
	expander[0]->writePin(6,0);
	expander[0]->writePin(1,1);
	expander[0]->writePin(3,1);
	expander[0]->writePin(5,1);
	expander[0]->writePin(7,1);
	expander[0]->writePin(8,1);
	expander[0]->writePin(9,1);
	expander[0]->writePin(13,1);
	expander[0]->writePin(10,1);
	ThisThread::sleep_for(900);
	Buzzer.period( 0.0003f );
	Buzzer.write( 0.5f );
	ThisThread::sleep_for(100);
	Buzzer.write( 0.0f );
    expander[0]->writePin(10,0);
    expander[0]->writePin(8,0);
    expander[0]->writePin(9,0);

}




void beepSound(float frec){
	Buzzer.period( frec );
	Buzzer.write( 0.5f );
	ThisThread::sleep_for(80);
	Buzzer.write( 0.0f );
	Buzzer.period( 0.0003f );

}
#endif

#if USE_RFID

void bikeBlink(){

		if(bikeBlinking==true){
			blinkingSt=!blinkingSt;
			expander[0]->writePin(9,blinkingSt);
		}
		if(bikeBlinking2==true){
			blinkingSt2=!blinkingSt2;
			expander[0]->writePin(8,blinkingSt2);
		}


}
#endif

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





