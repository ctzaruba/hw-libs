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
	//DigitalOut Ext1 ( X11 );	//Extra pin1 Conector X
	DigitalOut Ext2 ( X12 );	//Extra pin2 Conector X
	DigitalOut Ext3 ( X14 );	//Extra pin3 Conector X

	DigitalOut BusSensor1 ( X01 );	//Bus detection pin 1
	DigitalOut BusSensor2 ( X03 );	//Bus detection pin 2

	InterruptIn BicyclePark1 ( X02 ); //Button bicycle parking 1
	InterruptIn BicyclePark2 ( X10 ); //Button bicycle parking 2

	DigitalOut Buzzer ( X09 );	//Buzzer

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


	PwmOut M1S(Y07);	// Speed control motor factory
	DigitalOut M2S ( Y05 ); // Enable control motor street

	DigitalIn PKS1 ( Y18 );  // Sensor Parking 1
	DigitalIn PKS2 ( Y20 );  // Sensor Parking 2
	DigitalIn PKS3 ( Y22 );  // Sensor Parking 3
	DigitalIn PKS4 ( Y24 );  // Sensor Parking 4

	DigitalIn TRSHS ( Y16 );  // Sensor trash 4
	DigitalOut TRSHLED ( X08 );	//LED trash

	DigitalIn button (Y26 ); //Pushbutton for factory

	AnalogOut AO1 ( Y23 );	// LED fading Street Lights 1
	//AnalogOut AO2 ( Y25 );	// LED fading Street Lights 2

	DigitalOut ELED1 ( Y15 );	//Output emergency led

	DigitalIn motionSensor ( X13 ); //MotionSensor Pinea

	DigitalOut LaserControl ( Y21 );	//Laser control pin
	InterruptIn Laser1 ( Y19 ); //Laser sensor 1
	InterruptIn Laser2 ( Y17 ); //Laser sensor 2


//Program variables============================================
   int programMode=0; // 0:all connected, 1:RFID and 7Segments, 2 Meteo.
   int secs=0;//seconds running the program
//Parking variables
   bool Parking1 = false;
   bool Parking2 = false;
   bool Parking3 = false;
   bool Parking4 = false;
//Trash variables
   bool trashEmpty = false;
//Street Lights variables
	bool incrementing=true;
	bool personDet = false;
	int secondsToDimm = 10;
	int secondsLeft=0;
	float analogVal = 0.0f;
	Ticker timerSensor;
	bool state_current = false;
	bool state_previous = false;
	bool movementSensorActive=true;

//Bicycle system variables
	int bicycleDetected = 0;
	int bicycleDetected2 = 0;
	bool bicycleLocked =false;
	bool bicycleLocked2 =false;
	char cardID[15];
	char cardID2[15];
	char cardIDLocked[15];
	char cardIDLocked2[15];
	bool RFIDActive = true;

//Bus wait time Variables
	int secondsTimer = 30;
	int secondsTimerM = 0;
	int secondsTimerS = 0;
	Ticker timer;
	TripleSevenSeg * seven_segment;// Object for LED segment display and LED bargraph
	TLC59116 * pwm_driver;
	bool sevenSegmentsActive = true;

//Laser and conveyor variables
	int numberOfElements=0;
	int factoryOn = 0;
	int buttonPressed=false;


//Laser and emergency stop variables
	int emergencyStop=-1;
	float laserSensorValue=0;
	float laserSensorValueInitial=0;
	Ticker tmrFactoryButton;


//Smart Mettering variables
	bool meteoShieldActive = true;
	int p=0,h=0,l=0;
	int t=0;

//LCD declaration
	ST7565 *glcd;
	Ticker lcdUpdate;
	int framesBlinkingBus=0;
	int framesConveyor=0;
	int busBlink=1;
	int conveyorStatus=0;
	int conveyorPos=0;
	int conveyorSpeed=0;
	int busPosX=0;
	int busPosY=0;
	int lcdPage=0;
	int totalPages=2;
	int secondsToShowPage=5;
	char str1[22];
	char str2[22];
	char str3[22];
	char str4[22];
	char str5[22];
	char str6[22];
	char str7[22];
	char str8[22];

	char str11[22];
	char str12[22];
	char str13[22];
	char str14[22];
	char str15[22];
	char str16[22];
	char str17[22];
	char str18[22];




//functions===================================================
void to_computer(const char* format, ...);//to write in console.
void buttonFactoryPressed();// pushbutton to start or stop conveyor pressed
void buttonBicyclePressed();// button detecting a bicycle was pressed
void buttonBicycleReleased();// button detecting a bicycle was released
void buttonBicycle2Pressed();// button detecting a bicycle 2 was pressed
void buttonBicycle2Released();// button detecting a bicycle 2 was released
void checkSensors();// function to check all digital sensors
void laserDetected();//laser was detected
void laserLost();//laser signal was lost
void secondPassed();//Funtion running every secind for the bus waiting time
void personDetected();//Function when movement is detected by sensor
void personNotDetected();//Function when movement is detected by sensor
void testProgram();//function testing inputs and outputs
void checkFactoryButton();// function to check if factory button is pressed
void updateLCD();// function to update the lcd content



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
	BicyclePark1.rise(&buttonBicyclePressed); //Set function for the bicycle button 2 rising edge
    BicyclePark1.fall(&buttonBicycleReleased); //Set function for the bicycle button 2 falling edge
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
	    timerSensor.attach(&checkSensors, 0.3);//motion sensor Timer initialization
	    tmrFactoryButton.attach(&checkFactoryButton, 0.05); // check factory button
//LCD Update
	    lcdUpdate.attach(&updateLCD, 0.1);// LCD update Timer inizialization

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

//LCD initialization
	PinName MOSI = X14;
	PinName MISO = X12;
	PinName CLK = X10;
	PinName A0 = X03;
	PinName RST = X01;
	PinName CS = X02;

	//New display instance -  MOSI MISO SCLK A0 RST CS
	glcd = new ST7565(MOSI, MISO, CLK, A0, RST, CS);
    // Init display
	glcd->begin();
    // Display grafical memory
	glcd->display();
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

	to_computer( "SensorAuto:%d" , PKS3.read()); //Read digital pin and sending the value trough Serial
	to_computer( ":SensorTrash:%d" , TRSHS.read()); //Read digital pin and sending the value trough Serial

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

    if ((bicycleDetected==1 || bicycleDetected2==1) && RFIDActive){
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

        		if( bicycleDetected==1 && bicycleLocked==false) sprintf(cardIDLocked, "%s%02X",cardIDLocked, RfChip.uid.uidByte[i]);
        		if( bicycleDetected2==1 && bicycleLocked2==false) sprintf(cardIDLocked2, "%s%02X",cardIDLocked2, RfChip.uid.uidByte[i]);
        		        		}
        	to_computer(":");
        }
        // Print Card type
        uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
        //to_computer("PICC Type: %s \n\r", RfChip.PICC_GetTypeName(piccType));
        if (bicycleDetected==1 && bicycleLocked==false) {bicycleLocked=true;}
                else if (cardID[0]==cardIDLocked[0]) {bicycleLocked=false; sprintf(cardIDLocked,"");;}
        if (bicycleDetected2==1 && bicycleLocked2==false) {bicycleLocked2=true;}
                else if (cardID2[0]==cardIDLocked2[0]) {bicycleLocked2=false; sprintf(cardIDLocked2,"");;}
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


    //Shileld Meteo Function
if(meteoShieldActive){

    //reading data from SHT21
    //temperature and humidity
    t = sht.readTemp();
    h = sht.readHumidity();
    p=-1;
    l=(32768-light.read_u16())/1000;
    to_computer("SHTt:%2.2f:SHTp:%2.2f:SHTh:%2.2f:",t,p,h);
    to_computer("SHTlight:%d:",32768-light.read_u16());
	}else{ to_computer("T:--:P:--:H:--:L:--:");}
 //End Shield Meteo

//Street lights function start
if(movementSensorActive){
	secondsLeft>0 ? analogVal=1 : analogVal=0.8;
    AO1=analogVal;
    //AO2=analogVal;
    to_computer("StreetLSecs:%d:PersonDetected:%d:",secondsLeft,personDet);
}else to_computer("StreetLSecs:0:PersonDetected:--:");
//Street lights function  end
to_computer("LaserInitial:%2.2f:LaserActual:%2.2f",laserSensorValueInitial,laserSensorValue);

to_computer(":programMode:%d:\n",programMode);
	Thread::wait(300);
}


void buttonFactoryPressed(){
	M21=1;
	factoryOn++;
	factoryOn>2 ? factoryOn=0 : 0;
	switch(factoryOn){
	case 0: M11=0; numberOfElements=0; LaserControl=0;
		break;
	case 1:M11=1; LaserControl=1;
	M1S.period( 1.0f ); // Setting period 4s
	M1S.write( 0.5f ); // 50% duty cycle, relative to the period
		break;
	case 2:M11=1; LaserControl=1;
	M1S.period( 0.5f ); // Setting period 4s
	M1S.write( 0.50f ); // 50% duty cycle, relative to the period
		break;
	default:M11=0;  numberOfElements=0; LaserControl=0;
	}



}
void buttonBicyclePressed(){
	bicycleDetected=1;





}
void buttonBicycleReleased(){

	bicycleDetected=0;


}

void laserDetected(){

	(factoryOn==1 || factoryOn==2) ? numberOfElements++: 0;
 ELED1=1;
	//emergencyStop=-1;


}

void laserLost(){
	//(factoryOn==2) ? emergencyStop=1: 0;
	//(emergencyStop==1) ? M11 = 0: 0;
	ELED1=0;

}
void secondPassed(){
	secondsTimer>0 ? secondsTimer-=1: 0;
	secondsTimerM=secondsTimer/60;
	secondsTimerS=(secondsTimer%60);

	secondsLeft>0 ? secondsLeft-=1: personDet=false;
	personDet ? secondsLeft=secondsToDimm: 0;
    secs++;
	if(secs>=secondsToShowPage) {lcdPage+1>totalPages? lcdPage=1:lcdPage++; secs=0;}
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
	   trashEmpty=TRSHS;
	   l=(32768-light.read_u16())/1000;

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

	switch(lcdPage){
	case 1:

		sprintf(str1,"Smart City           ");
		sprintf(str2,"   1    Bus    Lights");
		if(secondsLeft>0)
		sprintf(str3,"   2           IIIIII");
		else
		sprintf(str3,"   2           II    ");
		sprintf(str4,"   3           t:%d",secondsLeft);
		sprintf(str5,"   4                 ");
		sprintf(str6,"                     ");
		sprintf(str7,"   1          Trash: ");
		if(secondsTimerS>10)
		sprintf(str8,"   2    %d:%d  %s  ",secondsTimerM,secondsTimerS,trashDesc);
		else
		sprintf(str8,"   2    %d:0%d  %s  ",secondsTimerM,secondsTimerS,trashDesc);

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
		glcd->drawcircle(86+35, 11+20, 2, 1);
		glcd->drawline(86+35, 13+15, 86+35, 18+15, 1);
		glcd->drawline(84+35, 15+15, 88+35, 15+15, 1);}
		//light box:
		glcd->drawrect(90, 16, 35, 7, 1);
		//trash:
		if (trashEmpty==1) glcd->drawcircle(120, 58, 5, 1); else glcd->fillcircle(120, 58, 5, 1);
	    //Bus blinking
		if (busBlink) glcd->drawrect(50+busPosX*12, 18+busPosY*2, 7, 9, 0); else glcd->fillrect(50+busPosX*12, 18+busPosY*2, 7, 9, 0);
		glcd->display();

	break;

	case 2:
			if (factoryOn==1 || factoryOn==2)
			sprintf(str1,"Smart Factory     ON");
			else
			sprintf(str1,"Smart Factory    OFF");
			if (factoryOn==1){
			sprintf(str2,"Speed: 50%       ");conveyorSpeed=3;}
			else if (factoryOn==2){
			sprintf(str2,"Speed :100%       ");
			conveyorSpeed=5;}
			else{
			sprintf(str2,"Speed:0%        ");conveyorSpeed=0;}
			sprintf(str3,"#Prod:%d        ",numberOfElements);
			sprintf(str4,"                    ");
			sprintf(str5,"                    ");
			if(l>9)
			sprintf(str6,"L:%d                ",l);
			else
			sprintf(str6,"L:0%d                ",l);
			sprintf(str7,"T:%d                ",t);
			sprintf(str8,"H:%d                ",h);
			glcd->clear();
			glcd->drawstring(0,0,str1);
			glcd->drawline(0, 7, 127, 7, 1);
			glcd->drawstring(0,1,str2);
			glcd->drawstring(0,2,str3);
			glcd->drawstring(0,3,str4);
			glcd->drawstring(0,4,str5);
			glcd->drawstring(0,5,str6);
			glcd->drawstring(0,6,str7);
			glcd->drawstring(0,7,str8);

			//production band
			glcd->fillrect(92+17, 10, 12, 60, 1);
			if(-14+conveyorStatus*conveyorSpeed>0)
			glcd->drawrect(96+17, -14+conveyorStatus*conveyorSpeed, 4, 4, 0);
			if(-2+conveyorStatus*conveyorSpeed>0)
			glcd->drawrect(96+17, -2+conveyorStatus*conveyorSpeed, 4, 4, 0);
			glcd->drawrect(96+17, 10+conveyorStatus*conveyorSpeed, 4, 4, 0);
			glcd->drawrect(96+17, 22+conveyorStatus*conveyorSpeed, 4, 4, 0);
			glcd->drawrect(96+17, 34+conveyorStatus*conveyorSpeed, 4, 4, 0);
			glcd->drawrect(96+17, 46+conveyorStatus*conveyorSpeed, 4, 4, 0);
			glcd->drawrect(96+17, 58+conveyorStatus*conveyorSpeed, 4, 4, 0);
			glcd->display();
	break;
    default:
    break;
	}


}


void personDetected(){
	personDet=true;
	secondsLeft=secondsToDimm;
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

	Thread::wait(1000);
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



