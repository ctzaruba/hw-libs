#include "byzance.h"
#define SERIAL_HANDSHAKE_TIMEOUT 	10000 // 5000 ms
#define CLOUD_HANDSHAKE_TIMEOUT 	5000
enum state {
	OK = 0,
	SERIAL_CONNECTION_ERROR,
	CLOUD_CONNECTION_ERROR
};

struct ioda{

	int state_serial 			= OK;
	int state_cloud 			= OK;
	float voltage 				= 5.0;
	float CPU_temp				= 0.0;
	uint32_t connected_time		= 0;
	uint32_t uptime 			= 0;
	std::string ip 				= "0.0.0.0";
	uint32_t days,hours,min 	= 0;
	uint32_t cdays,chours,cmin 	= 0;

	void compute_uptime(){
		days = uptime / 86400;
		hours = (uptime - (days * 86400)) / 3600;
		min = (uptime - (days * 86400) - (hours * 3600)) / 60;
	}

	void compute_connected(){
		cdays = connected_time / 86400;
		chours = (connected_time - (cdays * 86400)) / 3600;
		cmin = (connected_time - (cdays * 86400) - (chours * 3600)) / 60;
	}

};

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);


// IO
DigitalOut ledGrn(X00);
DigitalOut ledOrn(X02);
DigitalOut ledRed(X04);
InterruptIn btn(X01);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(X11, X09); // tx, rx
#endif

Serial ioda2_serial(X06, X07);  // Serial communiation with IODA2 UART1()

// Thread
Thread state_monitor;
Timer t;
ioda ioda1;

// Global variables
volatile int ack_cloud 					= 0;
volatile int ack_serial 				= 0;
volatile bool button_state 				= false;
volatile bool digout_state 				= 0;
volatile int liveness_test 				= 0;
volatile int state_monitor_allowed 		= 1;
int loop_cnt = 0;

// Virtual IO
MESSAGE_INPUT(handshake_in, INTEGER, {
	to_computer("[RECIEVED MESSAGE CLOUD] \"%i\" \n", arg1);
	ack_cloud = arg1;
});

MESSAGE_OUTPUT(handshake, INTEGER);

// STRING INT INT FLOAT FLOAT
MESSAGE_OUTPUT(report_state_msg, STRING, FLOAT, FLOAT, FLOAT);


/**
 * Thread function used for state indication
 */
void statemonitor_function() {

	while (1) {

		if(state_monitor_allowed){

			// Everything OK
			if((ioda1.state_cloud == OK) && (ioda1.state_serial == OK)) {
				ledGrn = 1;
			} else {
				ledGrn = 0;
			}

			// Cloud connecton
			if(ioda1.state_cloud == OK){
				ledOrn = 0;
			}else{
				ledOrn = !ledOrn;
			}

			// Serial connection
			if(ioda1.state_serial == OK){
				ledRed = 0;
			}else{
				ledRed = !ledRed;
			}
		}
		ThisThread::sleep_for(300);
	}
}

/**
 * Callback called when button 1 is pushed, trigger test 1 
 */
void test_liveness() {

	liveness_test = 1;
	to_computer("[LIVENESS TEST] triggered \n");

}

/**
 * Report state of the IODA, send a message with uptime to cloud
 */
int report_state() {


	// Update Ioda1 state
	std::string s = Byzance::get_ip_address();
	ioda1.ip = s;
	Byzance::get_connected_time(&ioda1.connected_time);
	Byzance::get_uptime(&ioda1.uptime);
	Byzance::get_supply_voltage(&ioda1.voltage);
	Byzance::get_core_temp(&ioda1.CPU_temp);

	// Recompute to human readable format
	ioda1.compute_connected();
	ioda1.compute_uptime();

	//to_computer("[STATE REPORT] \t ip_address: %s \n, \t uptime: %d days  %dh  %dm : %d \n \t voltage: %f \n \t CPU temp: %f \n",ioda1.ip, ioda1.days, ioda1.hours, ioda1.min, up_t % 60, voltage, temp);
	to_computer("[STATE REPORT] send data to IODA2 \n");

	// STRING
	report_state_msg(ioda1.ip.c_str(), ioda1.uptime, ioda1.voltage, ioda1.CPU_temp);
	// Send status to Ioda 2


	// Wait for response
	ack_serial 	= 0;
	//char *tmp_buff[20];
	//strcmp(tmp_buff, ioda);
	ioda2_serial.printf("s:%s:%d:%d:%f:%f:%d:%d\n", ioda1.ip.c_str(), ioda1.uptime, ioda1.connected_time, ioda1.voltage, ioda1.CPU_temp,(int) ioda1.state_serial,(int) ioda1.state_cloud);
	t.start();
	int waiting = 0;
	while (waiting < SERIAL_HANDSHAKE_TIMEOUT) {

			if (ack_serial != 0) {
				break;
			}

		waiting = t.read_ms();
		ThisThread::sleep_for(10);

	}
	t.stop();
	t.reset();
	if (ack_serial > 0){

		to_computer("[STATE REPORT] Serial acknoledge recieved with latency %d ms\n", waiting);
		return waiting;

	}else{

		to_computer("[ERROR] IODA2 did not acknoledge a serial communication\n");
		return -1;

	}
}

/**
 * Test communication with cloud by sending a message. This message will be sent back by cloud
 * and IODA will compute latency of this communication
 * 
 * process: IODA send a random number as a SYN signal and wait for acknowledge signal (ACK) which
 * is equal to (SYN + 1). If the signal is recieved before timeout, handshake is succesfull and 
 * send back second ACK back to cloud ACK + 1 
 * 
 * \return - integer latency in ms or -1 in tha case of error
 */
int cloud_com_test() {

	int syn = rand() % 100 + 1;
	int waiting = 0;
	bool get_ack = false;
	Timer t;

	// Send SYN handshake signal 
	to_computer("[CLOUD_COM_TEST] Send SYN signal: %d \n", syn);
	handshake(syn);

	// Wait for response
	t.start();
	while (waiting < CLOUD_HANDSHAKE_TIMEOUT) {

		if (ack_cloud != 0) {
			get_ack = true;
			break;
		}

		waiting = t.read_ms();
		ThisThread::sleep_for(10);

	}
	t.stop();
	t.reset();

	if (get_ack && (ack_cloud == (syn + 1))) {

		to_computer("[CLOUD_COM_TEST] Received ACK : %d \n", ack_cloud);
		to_computer("[CLOUD_COM_TEST] Handshake was successful with latency %d \n", waiting);

		// Send ACK back to cloud
		handshake(ack_cloud + 1);
		ack_cloud = 0;
		return waiting;

	} else if (get_ack) {

		to_computer("[CLOUD_COM_TEST] Received ACK : %d \n", ack_cloud);
		to_computer("[ERROR] Handshake was not successful - wrong acknowledge %d \n ", ack_cloud);
		ack_cloud = 0;
		return -1;

	} else {

		to_computer("[ERROR] Handshake was not successful - TIMEOUT \n");
		ack_cloud = 0;
		return -1;

	}

}

void rx_interrupt() {

	while (ioda2_serial.readable()) {

		// Read char from serial
		char c = ioda2_serial.getc();
		to_computer("RECIEVED FROM IODA2: %c", c);
		// acknoledge flag
		if (c == '!'){

			ack_serial = 1;
		}
	}
}

void perform_livness_test(){

			state_monitor_allowed = 0;

			int wait_time = 150;
			int number_of_blinks = 4;

			ledRed = 0;
			ledGrn = 0;
			ledOrn = 0;

			for(int i=0; i < number_of_blinks; i++){

				ledGrn = 1;
				ledOrn = 0;
				ledRed = 0;
				ThisThread::sleep_for(wait_time);
				ledGrn = 0;
				ledOrn = 1;
				ledRed = 0;
				ThisThread::sleep_for(wait_time);
				ledGrn = 0;
				ledOrn = 0;
				ledRed = 1;
				ThisThread::sleep_for(wait_time);

			}

			ledRed = 0;
			ledGrn = 0;
			ledOrn = 0;

			state_monitor_allowed = 1;

}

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
}

void init() {



	ioda2_serial.baud(115200);
	ioda2_serial.attach(&rx_interrupt, Serial::RxIrq);

	// Add callback to button 1  
	btn.fall(&test_liveness);
	btn.mode(PullUp); 					// toto musi byt za attachnuti callbacku

	// Turn on state monitor
	state_monitor.start(statemonitor_function);
	state_monitor.set_priority(osPriorityLow);

}

void loop() {

	// Start test on button click
	if (liveness_test) {

		liveness_test = 0;
		perform_livness_test();

	}

	if (loop_cnt >= 30) {

		// Report IODA1 state to display driver (IODA2) by serial line 
		if (report_state() == -1){
			ioda1.state_serial = SERIAL_CONNECTION_ERROR;
		}else{
			ioda1.state_serial = OK;
		}

		if (cloud_com_test() == -1) {
			ioda1.state_cloud = CLOUD_CONNECTION_ERROR;
		}else{
			ioda1.state_cloud = OK;
		}

		// Reset loop counter
		loop_cnt = 0;
	}

	ThisThread::sleep_for(200);
	loop_cnt++;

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

