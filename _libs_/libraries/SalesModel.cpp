/*
 * SalesModel.cpp
 *
 *  Created on: Aug 2, 2018
 *      Author: andressosa
 */

#include "SalesModel.h"


SalesModel::SalesModel(int a, PinName sda, PinName scl,
		PinName light, PinName M1S, PinName Buzzer,
		PinName M2S, PinName button, PinName AO1,
		PinName AO2, PinName motion, PinName busSens,
		PinName safetySens):
		_light(light),_M1S(M1S),_Buzzer(Buzzer),
		_M2S(M2S),_button(button),_AO1(AO1),
		_AO2(AO2),_motion(motion),_busSens(busSens),
		_safetySens(safetySens),_i2c(sda,scl),
		_sht(&_i2c),_RfChip(sda,scl),_ms(&_i2c){


	expander[0] = new TCA6424A(TCA6424A_ADDRESS_ADDR_LOW);
//=====
	_M2S=0;// Set outputs for motor DC2
	_busSens.rise(callback(this,&SalesModel::laserDetected)); //Set function for the counting laser detection rising edge
	_safetySens.rise(callback(this,&SalesModel::laserSafetyDetected)); //Set function for the safety laser detection rising edge
	_safetySens.fall(callback(this,&SalesModel::laserSafetyLost));//Set function for the safety laser detection falling edge
	if(meteoShieldActive) _ms.cmd_reset();    // reset MS5637

// 7 Segment LED initialization
	seven_segment = new TripleSevenSeg();
	seven_segment->is_initialized();
	ThisThread::sleep_for(100);
// PWM driver init
	pwm_driver = new TLC59116();
	pwm_driver->initialize(X07, X06);     // I2C SDA, I2C SCL

	timer.attach(callback(this,&SalesModel::secondPassed), 1);//Bus Timer initialization
//I2C Expander initialization
	dirs[0] = 0b00000000;
	dirs[1] = 0b11000000;
	dirs[2] = 0b11110111;
	expander[0]->initialize(Y20, Y21);
	expander[0]->setAllDirection(dirs);
	//to_computer("I2C initizallized\n");

//=======
// RFID initialization
	_rc = _RfChip.PCD_Init();
	if(_rc){
	} else {
	//to_computer("RFchip init done\n");
	// Get the MFRC522 software version
	uint8_t v = _RfChip.PCD_ReadRegister(_RfChip.VersionReg);
	//to_computer("MFRC522 Software Version: 0x%02X", v);
	if (v == 0x91){
		//to_computer(" = v1.0");
	} else if (v == 0x92){
		//to_computer(" = v2.0");
	} else {
		//to_computer(" (unknown)");
	}
		//to_computer("\n");
	// When 0x00 or 0xFF is returned, communication probably failed
	if ((v == 0x00) || (v == 0xFF)) {
		//to_computer("WARNING: Communication failure, is the MFRC522 properly connected?");
		}
}
//=======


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
		glcd->begin();
		glcd->begin();
		glcd->selectDisplayTipe(2);
	    glcd2->selectDisplayTipe(2);
	    // Display grafical memory
		glcd->display();
		glcd2->display();
		ThisThread::sleep_for(1000);
		//LCD Update
		lcdUpdate.attach(callback(this,&SalesModel::updateLCD), 0.1);// LCD update Timer inizialization
	//=======

	//chceck sensors functions
		   timerSensor.attach(callback(this,&SalesModel::checkSensors), 0.3);//motion sensor Timer initialization
		   tmrFactoryButton.attach(callback(this,&SalesModel::checkFactoryButton), 0.05); // check factory button
		   factoryMotorControlTimer.attach(callback(this,&SalesModel::factoryMotorControl), 0.1);//factory motor control
		   emergencySoundTimer.attach(callback(this,&SalesModel::emergencySound), 0.1);//factory motor control
	//=====

				testProgram();



}

SalesModel::~SalesModel() {
	// TODO Auto-generated destructor stub
}


bool SalesModel::readAllSensors(){
	//Read all sensors
	        Parking1=expander[0]->readPin(20);
			Parking2=expander[0]->readPin(21);
		    Parking3=expander[0]->readPin(22);
			Parking4=expander[0]->readPin(23);

			bicyclePark= !expander[0]->readPin(18);
			bicyclePark2= !expander[0]->readPin(17);

			productSens=!expander[0]->readPin(15);
			if(productSens){
				if((factoryOn==1 || factoryOn==2) && productPassing==0){ numberOfElements++; productPassing=1;}
			}else{productPassing=0;}
			trashEmpty=!expander[0]->readPin(14);

			if(Parking1!=Parking1Last || Parking2!=Parking2Last || Parking3!=Parking3Last|| Parking4!=Parking4Last ){
			//beepSound(0.0008);
			Parking1Last=Parking1; Parking2Last=Parking2; Parking3Last=Parking3; Parking4Last=Parking4;
			}
			if(bicyclePark!=bicycleParkLast || bicyclePark2!=bicyclePark2Last || trashEmpty!=trashEmptyLast ){
			//beepSound(0.0009);
			bicycleParkLast=bicyclePark ; bicyclePark2Last=bicyclePark2 ; trashEmptyLast=trashEmpty;

			}
			return true;
}

bool SalesModel::updateLeds(){
	//turn Leds depending on read values
	    if(Parking1==1){expander[0]->writePin(0,1); expander[0]->writePin(2,0);}
		else {expander[0]->writePin(0,0); expander[0]->writePin(2,1);} // Parking spot 1
		if(Parking2==1){expander[0]->writePin(1,1); expander[0]->writePin(3,0);}
		else {expander[0]->writePin(1,0); expander[0]->writePin(3,1);} // Parking spot 2
		if(Parking3==1){expander[0]->writePin(4,1); expander[0]->writePin(6,0);}
		else {expander[0]->writePin(4,0); expander[0]->writePin(6,1);} // Parking spot 3
		if(Parking4==1){expander[0]->writePin(5,1); expander[0]->writePin(7,0);}
		else {expander[0]->writePin(5,0); expander[0]->writePin(7,1);} // Parking spot 4

		if(bicycleLocked==1){expander[0]->writePin(9,1);}
			else {expander[0]->writePin(9,0);} //Bike parking 1
		if(bicycleLocked2==1){expander[0]->writePin(8,1);}
				else {expander[0]->writePin(8,0);} //Bike parking 1

		if(trashEmpty==1){expander[0]->writePin(13,1);}
		else {expander[0]->writePin(13,0);} //Trash led

		if(emergencyStop>-1){expander[0]->writePin(10,1);}
			else {expander[0]->writePin(10,0);} //Emergency leds
	return true;
}

bool SalesModel::updateBusMovement(){
	if(secondsRunning>5 && secondsRunning<8){
			_M1S.period( 0.05f ); // Setting period 0.1s

		}
	return true;
}

bool SalesModel::updateFactoryMovement(){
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

		if (Parking4==0 && bossArrived==false && secondsRunning>5 ){
				   buttonFactoryPressed();
				   bossArrived=true;}
return true;

}

bool SalesModel::checkBikeParkingSystem(){
    // Shield RFID Function
    if (bicyclePark==1 && secondsLocked1>5){
    	//to_computer("Bike 1 ");
     if (_RfChip.PICC_IsNewCardPresent()){
        // Select one of the cards
        if (_RfChip.PICC_ReadCardSerial()){
        	// Print Card UID
        	//to_computer(":ID:");
        	sprintf(cardID, "");
        	for (uint8_t i = 0; i < _RfChip.uid.size; i++){
        		sprintf(cardID, "%s%02X",cardID, _RfChip.uid.uidByte[i]);
                if(bicycleLocked==false) sprintf(cardIDLocked, "%s%02X",cardIDLocked, _RfChip.uid.uidByte[i]);
                }
        }
        // Print Card type
                uint8_t piccType = _RfChip.PICC_GetType(_RfChip.uid.sak);
                bool cardAccepted=true;
                for (int i = 0; i < 15; i++){if(cardID[i]!=cardIDLocked[i]) cardAccepted=false;}
                if (bicyclePark==1 && bicycleLocked==false) {bicycleLocked=true; secondsLocked1=0; beepSound(0.0002);}
                else if (bicyclePark==1 && bicycleLocked==true && cardAccepted) {bicycleLocked=false; sprintf(cardIDLocked,"");beepSound(0.0002);}
                else if(bicyclePark==1 && bicycleLocked==true && cardAccepted==false){beepSound(0.0009);beepSound(0.0009);}

               // to_computer(" IDfound:%s IDlocked:%s locked:%d: \n", cardID, cardIDLocked, bicycleLocked);

             }
             else{//to_computer("NO card");
            	 }
             }


            if (bicyclePark2==1 && secondsLocked2>5){
                 if (_RfChip.PICC_IsNewCardPresent()){
                    // Select one of the cards
                    if (_RfChip.PICC_ReadCardSerial()){
                    	// Print Card UID
                    	//to_computer(":ID:");
                    	sprintf(cardID, "");
                    	for (uint8_t i = 0; i < _RfChip.uid.size; i++){
                    		sprintf(cardID, "%s%02X",cardID, _RfChip.uid.uidByte[i]);
                    		if(bicycleLocked2==false) sprintf(cardIDLocked2, "%s%02X",cardIDLocked2, _RfChip.uid.uidByte[i]);
                    		        		}

                    }
                    bool cardAccepted=true;
                    for (int i = 0; i < 15; i++){if(cardID[i]!=cardIDLocked2[i]) cardAccepted=false;}
                    if (bicyclePark2==1 && bicycleLocked2==false) {bicycleLocked2=true; secondsLocked2=0; beepSound(0.0002);}
                    else if (bicyclePark2==1 && bicycleLocked2==true && cardAccepted) {bicycleLocked2=false; sprintf(cardIDLocked2,""); beepSound(0.0002);}
                    else if(bicyclePark2==1 && bicycleLocked2==true && cardAccepted==false){beepSound(0.0009);beepSound(0.0009);}
                 }
                }

        return true;
}

bool SalesModel::updateSevenSegmentsShield(){
	  //Start 7Segments LEd function plus bus Wait time
	    seven_segment->display_number(secondsTimerS,0);// Display time left for bus
return true;

}
bool SalesModel::readMeteoShield(){
	//Shileld Meteo Function
	    //reading data from SHT21
	    //temperature and humidity
	    t = _sht.readTemp();
	    h = _sht.readHumidity();
	    p=-1;
	    l=(32768-_light.read_u16())/1000;
	 //End Shield Meteo
	return true;
}
bool SalesModel::updateStreetLights(){
	//Street lights function start
		secondsLeftToDimm>0 ? lightValue=1 : lightValue=0.8;
	    _AO1=lightValue;
	    _AO2=lightValue;

	return true;
}

void SalesModel::buttonFactoryPressed(){
	factoryOn++;
	factoryOn>2 ? factoryOn=0 : 0;
	if (suitcaseOn==false){suitcaseOn=true; _M1S.write( 0.3f ); beepSound(0.0001);}
}


void SalesModel::laserDetected(){

	if(busSensor1==0 && secondsMoving>3 ) {
	busSensor1=_busSens;
	busWaiting=true;}



}


void SalesModel::laserSafetyDetected(){

	emergencyStop==1 ? emergencyStop=0:0;
}

void SalesModel::laserSafetyLost(){
	if(factoryOn==1 || factoryOn==2){
		emergencyStop=1;
	    factoryOn=0;


	}
}
void SalesModel::secondPassed(){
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
	if(busPosY==14 && busPosX==1) secondsTimer=13;


	secondsLeftToDimm>0 ? secondsLeftToDimm-=1: personDet=false;
	personDet ? secondsLeftToDimm=secondsToDimm: 0;

	if (bicycleLocked){secondsLocked1++;}
	if (bicycleLocked2){secondsLocked2++;}


}


void SalesModel::checkSensors(){
	state_current = _motion.read();
	    if (state_current != state_previous) {
	        if (state_current) {
	        	personDetected();
	        } else {
	        	personNotDetected();
	        }
	        state_previous = state_current;
	    }



	   l=(32768-_light.read_u16())/1000;
	   bicyclePark=bicyclePark;
	   bicyclePark2=bicyclePark2;

}
void SalesModel::updateLCD(){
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


void SalesModel::personDetected(){
	personDet=true;
	secondsLeftToDimm=secondsToDimm;
	}
void SalesModel::personNotDetected(){
	personDet=false;

	}

void SalesModel::testProgram(){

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
	_Buzzer.period( 0.0003f );
	_Buzzer.write( 0.5f );
	ThisThread::sleep_for(100);
	_Buzzer.write( 0.0f );
    expander[0]->writePin(10,0);
}

void SalesModel::checkFactoryButton(){

	if (_button.read()==0){
		if (buttonPressed==false){
			buttonFactoryPressed();
			buttonPressed=true;
		}

	}else{
		buttonPressed=false;

	}

}

void SalesModel::factoryMotorControl(){
	switch(factoryOn){
			case 0: _M2S=0; break;
			case 1:
			if(cyclesMotorControl==0) {_M2S=0;}
			if(cyclesMotorControl>8) {_M2S=1; cyclesMotorControl=-1;}

			break;
			case 2:
				if(cyclesMotorControl==0) {_M2S=0;}
				if(cyclesMotorControl>4) {_M2S=1; cyclesMotorControl=-1;}
			break;
			default:;
			}
	cyclesMotorControl++;

}

void SalesModel::emergencySound(){
	 beepCount++;
if(emergencyStop!=-1){
		 if(!beepOn && beepCount<6) {_Buzzer.write( 0.5f ); beepOn=true;}
		 else {_Buzzer.write( 0.0f ); beepOn=false;}

		if (beepCount>30){beepCount=0;}
}
}

void SalesModel::beepSound(float frec){
	_Buzzer.period( frec );
	_Buzzer.write( 0.5f );
	ThisThread::sleep_for(80);
	_Buzzer.write( 0.0f );
	_Buzzer.period( 0.0003f );

}



