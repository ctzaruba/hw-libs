// Main library===============================================
#include "byzance.h"
// Shield Meteo Libraries=====================================
#include "ms5637.h"
#include "SHT21_ncleee.h"
#include "DHT.h"
// Shield RFID Library========================================
#include "MFRC522.h"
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

	DigitalOut DO1 ( Y20 );	//LED for sensor IR
	DigitalOut DO2 ( Y16 );	//Output 1 motor DC
	DigitalOut DO3 ( Y18 );	//Output 2 Motor DC
	DigitalIn DI1 ( Y22 );  // Sensor IR
	AnalogOut AO1 ( Y23 );	// LED fading
	PwmOut pwm ( Y25 );		//LED PWM
	InterruptIn button ( Y24 ); //Pushbutton
	InterruptIn button2 ( Y26 ); //Button bicycle

//Program variables============================================
//Street Lights variables
	bool incrementing=true;
	float analogVal = 0.0f;

//Bicycle system variables
	bool bicycleDetected = false;

//functions===================================================
void to_computer(const char* format, ...);//to write in console.
void buttonFactoryPressed();// pushbutton to start or stop conveyor pressed
void buttonBicyclePressed();// button detecting a bicycle was pressed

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
	button2.rise(&buttonBicyclePressed); //Set function for the interrupt rising edge

	ms.cmd_reset();    // reset MS5637
// RFID initialization
	rc = RfChip.PCD_Init();
		if(rc){
			to_computer("*******************\n");
			to_computer("*  RFchip init failed\n");
			to_computer("*******************\n");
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

	//Fading Function start
    if(incrementing==true)analogVal+=0.1;else analogVal-=0.1;
    if(analogVal<0.5){analogVal=0.5; incrementing=true;}
    if(analogVal>1){analogVal=1; incrementing=false;}
    AO1=analogVal;
    //Fading function end

    // Shield RFID Function
     if (RfChip.PICC_IsNewCardPresent()){
        to_computer(":RF:1");
        // Select one of the cards
        if (RfChip.PICC_ReadCardSerial()){
        	// Print Card UID
        	to_computer(":ID:");
        	for (uint8_t i = 0; i < RfChip.uid.size; i++){
        		to_computer("%02X", RfChip.uid.uidByte[i]);
        		}
        	to_computer(":\n");
        }
        // Print Card type
        uint8_t piccType = RfChip.PICC_GetType(RfChip.uid.sak);
        //to_computer("PICC Type: %s \n\r", RfChip.PICC_GetTypeName(piccType));
     } else {
        to_computer(":RF:0:ID:0:\n");
       }
        //End RFID function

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


/* //Shileld Meteo Function

    //reading data from MS5637
    //pressure and temperature

    float t = ms.calcTemp();
    float p = ms.calcPressure();
    float h=-1;
    to_computer("ms5637: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);


    //reading data from SHT21
    //temperature and humidity

    t = sht.readTemp();
    h = sht.readHumidity();
    p=-1;
    to_computer("sht21: t = %2.2f\t p = %4.f\t h= %2.2f\n", t,p,h);
    to_computer("light = %d\n",32768-light.read_u16());
    static float filtered=0;
    for(uint8_t i=0; i<16; i++){
    float pom = pt1000.read();
    float r = PT1000_R*(1-4*(pom-0.5)/PT1000_A);
    t=PT1000_K*r+PT1000_Q;
    filtered=t*0.2+filtered*0.8;
    }
    to_computer("pt1000 tf = %f\n",filtered);

*/ //End Shield Meteo

	Thread::wait(300);
}


void buttonFactoryPressed(){
DO3 = !DO3;
}
void buttonBicyclePressed(){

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



