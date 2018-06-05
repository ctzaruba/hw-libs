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

//Declaration of USB mode=====================================
#define BYZANCE_OVER_USB 0
#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif
	uint32_t tmp32 = 0;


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

//Shield RFID Elements=======================================
MFRC522    RfChip(X07, X06);// (SDA,SCL,RST) RST is optional
int rc = 0;


//Declaration of inputs and putputs===========================
    DigitalOut BusSensor1 ( X01 );	//Bus detection pin 1
	DigitalOut BusSensor2 ( X03 );	//Bus detection pin 2

	DigitalIn BicyclePark1 ( Y05 ); //Button bicycle parking 1
	DigitalIn BicyclePark2 ( Y13 ); //Button bicycle parking 2

	DigitalOut PK1G ( Y08 );	//LED parking 1
	DigitalOut PK1R ( Y10 );	//LED parking 2
	DigitalOut PK2G ( Y03 );	//LED parking 3
	DigitalOut PK2R ( Y04 );	//LED parking 4
	DigitalOut PK3G ( Y06 );	//LED parking 5
	DigitalOut PK3R ( Y01 );	//LED parking 6
	//DigitalOut PK4G ( Y00 );	//LED parking 7
	DigitalOut PK4R ( Y02 );	//LED parking 8

	DigitalOut BPK1 ( Y12 );	//LED parking 9 Bicycle 1
	DigitalOut BPK2 ( Y14 );	//LED parking 10 Bicycle 2

	DigitalOut M11 ( Y09 );	//Output 1 motor DC1
	DigitalOut M21 ( Y11 );	//Output 2 motor DC1
	PwmOut 	   M1S ( Y07 );	// Speed control motor factory

	DigitalIn PKS1 ( Y18 );  // Sensor Parking 1
	DigitalIn PKS2 ( Y20 );  // Sensor Parking 2
	DigitalIn PKS3 ( Y22 );  // Sensor Parking 3
	DigitalIn PKS4 ( Y24 );  // Sensor Parking 4

	DigitalIn TRSHS ( Y16 );  // Sensor trash 4
	DigitalOut TRSHLED ( X08 );	//LED trash

	DigitalIn button (Y26 ); //Pushbutton for factory

	AnalogOut AO1 ( Y23 );	// LED fading Street Lights 1
	AnalogOut AO2 ( Y25 );	// LED fading Street Lights 2

	DigitalOut ELED1 ( Y15 );	//Output emergency led
	DigitalOut Buzzer ( X09 );	//Buzzer

	DigitalIn motionSensor ( X13 ); //MotionSensor Pinea

	DigitalOut LaserControl ( Y21 );	//Laser control pin
	InterruptIn Laser1 ( Y19 ); //Laser sensor 1
	InterruptIn Laser2 ( Y17 ); //Laser sensor 2

//I2C Expander variables=======================================
TCA6424A* expander[2];
uint8_t dirs[3];

//Program variables============================================

//Parking variables
   bool Parking1 = false;
   bool Parking2 = false;
   bool Parking3 = false;
   bool Parking4 = false;
//Trash variables
   bool trashEmpty = false;
//Street Lights variables
	bool personDet = false;
	int secondsToDimm = 10;
	int secondsLeftToDimm=0;
	float lightValue = 0.0f;
	Ticker timerSensor;
	bool state_current = false;
	bool state_previous = false;

//Bicycle system variables
	int bicycleDetected = 0;
	int bicycleDetected2 = 0;
	bool bicycleLocked =false;
	bool bicycleLocked2 =false;
	char cardID[15];
	char cardID2[15];
	char cardIDLocked[15];
	char cardIDLocked2[15];

//Bus wait time Variables
	int secondsTimer = 30;
	int secondsTimerM = 0;
	int secondsTimerS = 0;
	Ticker timer;
	TripleSevenSeg * seven_segment;// Object for LED segment display and LED bargraph
	TLC59116 * pwm_driver;

//Laser and conveyor variables
	int numberOfElements=0;
	int factoryOn = 0;
	int buttonPressed=false;
	int bossArrived=false;


//Laser and emergency stop variables
	int emergencyStop=-1;
	Ticker tmrFactoryButton;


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
float lcdY(float a);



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

	M11=0;// Set outputs for motor DC1
	M21=0;// Set outputs for motor DC2
	//button.rise(&buttonFactoryPressed); //Set function for the interrupt rising edge
	Laser1.rise(&laserDetected); //Set function for the counting laser detection rising edge
	Laser1.fall(&laserLost);//Set function for the counting laser detection falling edge
	Laser2.rise(&laserSafetyDetected); //Set function for the safety laser detection rising edge
	Laser2.fall(&laserSafetyLost);//Set function for the safety laser detection falling edge
	if(meteoShieldActive) ms.cmd_reset();    // reset MS5637

// 7 Segment LED initialization
	 // sSven_segment
	    seven_segment = new TripleSevenSeg();
	    seven_segment->is_initialized();
	    Thread::wait(100);
	    // PWM driver init
	    pwm_driver = new TLC59116();
	    pwm_driver->initialize(X07, X06);     // I2C SDA, I2C SCL

	    timer.attach(&secondPassed, 1);//Bus Timer initialization
//Motion sesnsor function initialization
	    timerSensor.attach(&checkSensors, 0.3);//motion sensor Timer initialization
	    tmrFactoryButton.attach(&checkFactoryButton, 0.05); // check factory button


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

//LCD initialization
	PinName MOSI = X14;
	PinName MISO = X12;
	PinName CLK = X10;
	PinName A0 = X03;
	PinName RST = X01;
	PinName CS = X02;
	PinName CS2 = X15;

	//New display instance -  MOSI MISO SCLK A0 RST CS
	glcd = new ST7565(MOSI, MISO, CLK, A0, RST, CS);
	glcd2 = new ST7565(MOSI, MISO, CLK, A0, RST, CS2);
    // Init display
	glcd->begin();
    // Display grafical memory
	glcd->display();
	Thread::wait(5000);
	//LCD Update
	lcdUpdate.attach(&updateLCD, 0.1);// LCD update Timer inizialization
//=======
//I2C Expander initialization
	expander[0] = new TCA6424A(TCA6424A_ADDRESS_ADDR_LOW);
	dirs[0] = 0x00;//dirs[0] = 0x00;
	dirs[0] = 0x00;//dirs[1] = 0x03;
	dirs[0] = 0x00;//dirs[2] = 0xEF;
	//expander[0]->initialize(Y20, Y21);
	//expander[0]->setAllDirection(dirs);

//=======

	#if BYZANCE_OVER_USB
	to_computer("running over USB\n");
	#else
	to_computer("running over SERIAL\n");
	#endif
    to_computer("ip=%s\n", Byzance::get_ip_address());
	Byzance::get_uptime(&tmp32);
			to_computer("uptime=%d\n", tmp32);

			testProgram();

}

void loop(){

	//to_computer( "SensorAuto:%d" , PKS3.read()); //Read digital pin and sending the value trough Serial
	//to_computer( ":SensorTrash:%d" , TRSHS.read()); //Read digital pin and sending the value trough Serial

	if(PKS1.read()==1){PK1G = 1; PK1R = 0;}
	else {PK1G = 0; PK1R = 1;}; // if Sensor detects car turns the trash led on

	if(PKS2.read()==1){PK2G = 1; PK2R = 0;}
		else {PK2G = 0; PK2R = 1;}; // if Sensor detects car turns the trash led on

	if(PKS3.read()==1){PK3G = 1; PK3R = 0;}
		else {PK3G = 0; PK3R = 1;}; // if Sensor detects car turns the trash led on

	if(PKS4.read()==1){ PK4R = 0;}
		else { PK4R = 1;}; // if Sensor detects car turns the trash led on


	if(TRSHS.read()==1) TRSHLED = 0; else TRSHLED = 1 ; // if Sensor detects an object turns the trash led on

    // Shield RFID Function
	bicycleLocked?  BPK1=1 : BPK1=0;
	bicycleLocked2?  BPK2=1 : BPK2=0;

    if (bicycleDetected==1 || bicycleDetected2==1){
     if (RfChip.PICC_IsNewCardPresent()){
        //to_computer(":RF:1");
        // Select one of the cards
        if (RfChip.PICC_ReadCardSerial()){
        	// Print Card UID
        	//to_computer(":ID:");
        	sprintf(cardID, "");
        	for (uint8_t i = 0; i < RfChip.uid.size; i++){
        		//to_computer("%02X", RfChip.uid.uidByte[i]);
        		sprintf(cardID, "%s%02X",cardID, RfChip.uid.uidByte[i]);

        		if( bicycleDetected==1 && bicycleLocked==false) sprintf(cardIDLocked, "%s%02X",cardIDLocked, RfChip.uid.uidByte[i]);
        		if( bicycleDetected2==1 && bicycleLocked2==false) sprintf(cardIDLocked2, "%s%02X",cardIDLocked2, RfChip.uid.uidByte[i]);
        		        		}
        	//to_computer(":");
        }
        // Print Card type
        uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
        if (bicycleDetected==1 && bicycleLocked==false) {bicycleLocked=true;}
                else if (bicycleDetected==1 && bicycleLocked==true && cardID[0]==cardIDLocked[0]) {bicycleLocked=false; sprintf(cardIDLocked,"");}
        if (bicycleDetected2==1 && bicycleLocked2==false) {bicycleLocked2=true;}
                else if (bicycleDetected2==1 && bicycleLocked2==true && cardID2[0]==cardIDLocked2[0]) {bicycleLocked2=false; sprintf(cardIDLocked2,"");;}
     }
    }
        //End RFID function

    //Start 7Segments LEd function plus bus Wait time
    seven_segment->display_number(secondsTimerM,0);// Display time left for bus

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
 to_computer("P1:%d:P2:%d:P3:%d:P4:%d:B1:%d:B2:%d:Bikelocked1:%d:Bikelocked2:%d:NFCID1:%s:NFCID2:%s:BustTime:%d:BusPosX:%d:BusPosY:%d:LightsTime:%d:personDetected:%d:TrashCan:%d:FactoryState:%d:Nproducts:%d:Light:%d:Temperature:%d:Humidity:%d:EmergencyStop:%d:\n",Parking1,Parking2,Parking3,Parking4,bicycleDetected,bicycleDetected2,bicycleLocked,bicycleLocked2,cardID,cardID2,secondsTimerS,busPosX,busPosY,secondsLeftToDimm,personDet,trashEmpty,factoryOn,numberOfElements,l,t,h,emergencyStop);

Thread::wait(200);
}


void buttonFactoryPressed(){
	M21=1;
	factoryOn++;
	factoryOn>2 ? factoryOn=0 : 0;
	switch(factoryOn){
	case 0: M11=0; LaserControl=0;
		break;
	case 1:M11=1; LaserControl=1; ELED1=0;
	emergencyStop==0? emergencyStop=-1:0;
	M1S.period( 1.0f ); // Setting period 4s
	M1S.write( 0.5f ); // 50% duty cycle, relative to the period
		break;
	case 2:M11=1; LaserControl=1;
	M1S.period( 0.5f ); // Setting period 4s
	M1S.write( 0.50f ); // 50% duty cycle, relative to the period
		break;
	default:M11=0;  LaserControl=0;
	}



}


void laserDetected(){

	(factoryOn==1 || factoryOn==2) ? numberOfElements++: 0;




}

void laserLost(){



}

void laserSafetyDetected(){

	emergencyStop==1 ? emergencyStop=0:0;
}

void laserSafetyLost(){
	if(factoryOn==1 || factoryOn==2){
		M11 = 0;
		emergencyStop=1;
	    ELED1=1;
	    factoryOn=0;
	    LaserControl=0;
	}
}
void secondPassed(){
	secondsTimer>0 ? secondsTimer--: 0;
	secondsTimerM=secondsTimer/60;
	secondsTimerS=(secondsTimer%60);


	secondsLeftToDimm>0 ? secondsLeftToDimm-=1: personDet=false;
	personDet ? secondsLeftToDimm=secondsToDimm: 0;
	if(busPosY+1>14 && busPosX==0) {busPosX++;}
	else if(busPosX==1 && busPosY-1>-1){ busPosY--;}
	else if(busPosX==0 && busPosY<15){ busPosY++;}
	else if(busPosY-1<0 && busPosX==1) {busPosX=0;}
	if(busPosY==14 && busPosX==1) secondsTimer=30;
}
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

	   Parking1=PKS1;
	   Parking2=PKS2;
	   Parking3=PKS3;
	   Parking4=PKS4;
	   if (Parking4==0 && bossArrived==false){
		   buttonFactoryPressed();
		   bossArrived=true;

	   }
	   trashEmpty=TRSHS;
	   l=(32768-light.read_u16())/1000;
	   bicycleDetected=BicyclePark1;
	   bicycleDetected2=BicyclePark2;

}
void updateLCD(){
	framesBlinkingBus++;
	framesBlinkingBus>5 && framesBlinkingBus<10 ? busBlink=1:busBlink=0;
	framesBlinkingBus>10? framesBlinkingBus=0:0;

	framesConveyor++;
	if(framesConveyor>3){ conveyorStatus++; framesConveyor=0;}
	conveyorStatus>4? conveyorStatus=0:0;

	char trashDesc[5];
	if(trashEmpty) sprintf(trashDesc,"Empty"); else sprintf(trashDesc,"Full");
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

		//glcd->resumeConnection();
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
		if (!bicycleDetected) {glcd->drawcircle(3, 52, 3, 1);}else {glcd->fillcircle(3, 52, 3, 1); }
		if (!bicycleDetected2) {glcd->drawcircle(3, 60, 3, 1);}else {glcd->fillcircle(3, 60, 3, 1);}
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
		if (trashEmpty==1) glcd->drawcircle(120, 58, 5, 1); else glcd->fillcircle(120, 58, 5, 1);
	    //Bus blinking
		if (busBlink) glcd->drawrect(50+busPosX*12, 18+busPosY*2, 7, 9, 0); else glcd->fillrect(50+busPosX*12, 18+busPosY*2, 7, 9, 0);
		glcd->display();
		//glcd->pauseConnection();



			//glcd2->resumeConnection();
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
			sprintf(str8,"Humid:%d            ",h);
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

			//Emergency stop
			if (emergencyStop>=0) glcd->drawcircle(77, 35, 20, 20);

			glcd2->display();

			//glcd2->pauseConnection();





}


void personDetected(){
	personDet=true;
	secondsLeftToDimm=secondsToDimm;
	}
void personNotDetected(){
	personDet=false;

	}

void testProgram(){
	PK1G=1;
	PK2G=1;
	PK3G=1;
	//PK4G=1;

	BPK1=0;
	BPK2=0;

	TRSHLED=0;
	ELED1=0;

    //for(int i=0;i<24;i++){
	//expander[0]->writePin(i,1);
	//}
   // to_computer("Encendidos\n");
	Thread::wait(1000);
	PK1G=0;
	PK2G=0;
	PK3G=0;
	//PK4G=0;

	PK1R=1;
	PK2R=1;
	PK3R=1;
	PK4R=1;

	BPK1=1;
	BPK2=1;

	TRSHLED=1;
	ELED1=1;
	//for(int i=0;i<24;i++){
	//expander[1]->writePin(i,0);}
	//to_computer("Apagados\n");

	//Thread::wait(1000);
	ELED1=0;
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





