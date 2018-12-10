#include "byzance.h"
#include "nsdynmemLIB.h"
#include "nsdynmemLIB.h"

#define BYZANCE_OVER_USB 0
//#define RS_PERIPHERAL


RawSerial		pc(X11, X09); // tx, rx

DigitalOut ledRed(LED_RED);

DigitalOut ledBlue(LED_BLUE);


uint32_t tmp32 = 0;
#include "LoWPANNDInterface.h"
#include "RSTransciever.h"
extern LoWPANNDInterface mesh;
#define LED_STATE_ON	0
#define LED_STATE_OFF	1

//extern const mem_stat_t *mesh_heap_info;
/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);


static Timeout to;		//timeout
static osThreadId tID;	//thread ID



// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect

void pre_init(){
	Byzance::led_module(false);
	ledRed=LED_STATE_OFF;
	ledBlue=LED_STATE_OFF;
}

void init(){
	pc.baud(RS_BAUDRATE);

}

static volatile uint8_t buffer;
void timeout_rs(){
	to.detach();
	osSignalSet(tID,RS_SIGNAL_TIMEOUT);//t_p->signal_set(RS_SIGNAL_TIMEOUT);
}

/*
 * new_char
 *
 * function is attached as interrupt
 * called when new char arrived on UART
 */
void new_char(){
	buffer=pc.getc();
	osSignalSet(tID,RS_SIGNAL_NEW_CHAR);//t_p->signal_set();
	return;
}





void loop(){
	tID = Thread::gettid();						//


#ifdef RS_PERIPHERAL
	ledBlue=LED_STATE_ON;
	while(!Byzance::get_connected_link()){
		ThisThread::sleep_for(200);
		ledBlue=!ledBlue;
	}
	ledBlue=LED_STATE_ON;
	RSTransciever::init(MODE_PERIPHERAL,&mesh,&pc, X12);	//call init as peripheral
#else
	ThisThread::sleep_for(7000);
	ledBlue=LED_STATE_ON;
	RSTransciever::init(MODE_CENTRAL,&pc);			//call init as central
#endif

	uint32_t counter=0;
	uint8_t circular[RS_MAX_MSG_LEN];					//circular recieving buffer
	pc.attach(new_char,RawSerial::RxIrq);							//attach interrupt which sets NEW_MSG signal

	while(1){
		to.attach_us(timeout_rs,RS_DELAY);			//timeout
		osEvent evt = Thread::signal_wait(0);		//wait for any signal forever (timeout or new char)
		to.detach();								//detach timeout
		if (evt.status == osEventSignal){			//if event is signal
			if(evt.value.signals & RS_SIGNAL_TIMEOUT ){		//signal by timeout
				if(counter>0){								//if any data
					RSTransciever::send(circular,counter);	//send it to lowpan
				}
				counter=0;
				ledRed=LED_STATE_OFF;
			}
			else if(evt.value.signals & RS_SIGNAL_NEW_CHAR){	//signal by recieving new char
				ledRed=LED_STATE_ON;
				NVIC_DisableIRQ(UART4_IRQn);
				circular[counter]=buffer;						//store char to circular buffer
				NVIC_EnableIRQ(UART4_IRQn);
				counter++;									//prepare for next step
				if(counter>=RS_MAX_MSG_LEN){					//if buffer overflows
					counter=0;								//set it to zero - this should never happen due to right RS_MAX_MSG_LEN
				}
			}
		}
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



