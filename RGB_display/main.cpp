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
#define  PIN_CLK  X06
#define  PIN_LAT  X07
#define  PIN_OE   X08
#define  PIN_A    X09
#define  PIN_B    X10
#define  PIN_C    X11
#define  PIN_D    X12


char c;
char text_buffer[30];
int cnt = 1;
char clr = BLUE;
time_t timestamp = 0;
// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect


MESSAGE_INPUT(blocko_display, STRING, INTEGER, {
    pc.printf("message_in=%s %d\n", arg1, arg2);
});

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}




void init(){

	RGB_matrix::Init(PIN_R1,PIN_R2,PIN_G1 ,PIN_G2,PIN_B1,PIN_B2,
			PIN_CLK,PIN_LAT,PIN_OE,PIN_A,PIN_B,PIN_C,PIN_D);

	set_time(timestamp);
	pc.printf("uploaded from daplink \n");


}


void loop(){
	static uint16_t counter=0;
	counter++;
	if(counter>25){
		counter=0;
		pc.printf("ip is %s cpu load %d\n",Byzance::get_ip_address(),ByzanceCore::cpu_load);
		time(&timestamp);
		string str = "Palmovka 1 min";
		RGB_matrix::put_line(&str[0],1);
		str = "I WILL BYZANCE YOU!";
		RGB_matrix::put_line(&str[0],2);
		str = "UPTIME:";
		RGB_matrix::put_line(&str[0],3);
		str = "timestamp " + std::to_string(timestamp);
		RGB_matrix::put_row("Zastavka",10,4);
		cnt++;
		//Thread::wait(500);

		if (cnt > 10){

			clr++;
			if (clr > WHITE){
				clr = BLUE;
			}
			RGB_matrix::set_color(clr);

			cnt = 0;
		}
	}
	RGB_matrix::paint_all();
	Thread::wait(20);

}
