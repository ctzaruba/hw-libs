#include "byzance.h"
#include "OneWire.h"
#include "iButton.h"
//Code created by Andres Sosa
//iButton reader cables: white-> Plate  gray-> ground  yellow->Common Cathode  green-> Green LED anode  brown-> Red LED Anode
//connect Plate directly to the digital pin and to 3v3 trough a pull up resistor 2.2k.


#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

	/*
DigitalOut REDLED(X12);
DigitalOut GREENLED(X10);
OneWire ds(X14);
int keyStatus=0;
uint8_t present = 0;
uint8_t data[12];
uint8_t addr[8];
*/

iButton reader(X14, X10, X12);

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);
//void getKeyCode();
void show_code(char* code);

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

	//oneW= new OneWire(X00);
}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	if(reader.check_reader()){
		to_computer("reader not found");
	}

	reader.attach_button_found(&show_code);

}

void loop(){

	/*
	getKeyCode();
	if(keyStatus==3){
		GREENLED=1; REDLED=0;
		uint8_t i;
		to_computer("%02X",addr[7]);
	      for( i = 6; i >0; i--) {
	    	  to_computer(":");
	    	  to_computer("%02X",addr[i]);
	      }
	  }
	  else { to_computer("%d",keyStatus); GREENLED=0; REDLED=1;}

	to_computer("\n");
	 */

	Thread::wait(1000);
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

void show_code(char* code){
	to_computer("code is = %s\n", code);
}

/*
void getKeyCode(){
  present = 0;
  keyStatus=0;

  if ( !ds.search(addr)) {
      ds.reset_search();
      return;
  }


  if ( OneWire::crc8( addr, 7) != addr[7]) {
      keyStatus=1;
      return;
  }

  if ( addr[0] != 0x01) {
      keyStatus=2;
      return;
  }
  keyStatus=3;
  ds.reset();
}
*/



