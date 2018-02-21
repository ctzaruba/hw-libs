#include "byzance.h"
#include "RGB_matrix.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

#define  PIN_R1   X00
#define  PIN_G1   X01
#define  PIN_B1   X02
#define  PIN_R2   X03
#define  PIN_G2   X04
#define  PIN_B2   X05
#define  PIN_A    X06
#define  PIN_B    X07
#define  PIN_C    X08
#define  PIN_D    X09
#define  PIN_CLK  X10
#define  PIN_LAT  X11
#define  PIN_OE   X12


char c;
char text_buffer[30];
int cnt = 1;
char clr = BLUE;
time_t timestamp = 0;
static uint16_t counter=0;
static char color=RED;
static char bcg_color=WHITE;

void bin_busy(bool busy);
void to_computer(const char* format, ...);

// Masage inputy pro blok v Blocku
MESSAGE_INPUT(blocko_display_1, STRING, INTEGER, {
	RGB_matrix::put_row(arg1,arg2,0);
    pc.printf("message_in=%s %d\n", arg1, arg2);
});

MESSAGE_INPUT(blocko_display_2, STRING, INTEGER, {
	RGB_matrix::put_row(arg1,arg2,1);
    pc.printf("message_in=%s %d\n", arg1, arg2);
});

MESSAGE_INPUT(blocko_display_3, STRING, INTEGER, {
	RGB_matrix::put_row(arg1,arg2,2);
    pc.printf("message_in=%s %d\n", arg1, 11);
});

MESSAGE_INPUT(blocko_display_4, STRING, INTEGER, {
	RGB_matrix::put_row(arg1,arg2,3);
    pc.printf("message_in=%s %d\n", arg1, 11);
});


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

	//Inicializece statické třídy displeje
	RGB_matrix::Init(PIN_R1,PIN_R2,PIN_G1 ,PIN_G2,PIN_B1,PIN_B2,
			PIN_CLK,PIN_LAT,PIN_OE,PIN_A,PIN_B,PIN_C,PIN_D);

	set_time(timestamp);
  
  Byzance::attach_bin_busy(&bin_busy);

}


void loop(){


	counter++;

	if(counter>25){
		counter=0;
		pc.printf("ip is %s cpu load %d\n",Byzance::get_ip_address(),ByzanceCore::cpu_load);

		// Změní barvu kurzoru
		RGB_matrix::set_color(color);


		// změní barvu pozadí
		//RGB_matrix::set_background(bcg_color);

		color++;
		bcg_color++;

		if(color >= 8){
			color = 0;
		}

		if(bcg_color >= 8){
			bcg_color = 0;
		}

	}



	char *str = "Lazarska";
	int min = 22;

	// Vykreslí řádek - string se vypíše zleva, počet minut se odsadí zprava, třetí argumetn označuje číslo řádky
	RGB_matrix::put_row(str,min,1);

	char *str2 = "LONG SENTENCE";

	// Vykreslí jeden řádek na požadovaný řádek
	RGB_matrix::put_line(str2,2);

	Thread::wait(300);

}

void bin_busy(bool busy){
	if(busy){
		to_computer("*** BUSY: detaching ticker\n");
		RGB_matrix::detach_ticker();
	}
	/*
	else {
		to_computer("*** NOT BUSY: attaching ticker\n");
		RGB_matrix::attach_ticker();
	}
	*/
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


