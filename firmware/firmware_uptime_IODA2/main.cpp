#include "byzance.h"
#include "ST7565.h"


#define SERIAL_BUFFER_SIZE  100
#define HANDSHAKE_TIMEOUT	5000
#define LINE_HEIGHT 			8
#define CHAR_WIDTH 			6
#define START_LINE_LIST  	12
#define COLUMN_OFFSET		60
#define NUMBER_OF_PAGES 	2
// Lowpan network: Uptime_demo-a0a1a2a3a4a5a6a7a8a9aaabacadaeaf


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

// Global variables need for communication over serial
char buffer[SERIAL_BUFFER_SIZE];
char buffer_copy[SERIAL_BUFFER_SIZE];
char *parser;
int buff_pointer;
char c;

ST7565 *glcd;

int loop_cnt 					 	= 0;
int actual_page 					= 1;
// Flags
volatile int ack_cloud 				= 0;
int complete_line					= 0;
int reported 						= 0;
int state_monitor_allowed 			= 1;
int report_over_serial 				= 1;
volatile int liveness_test 			= 0;
volatile int warrning_flag			= 0;

// ------------------------ IO --------------------------------------
DigitalOut ledGrn(X00);
DigitalOut ledOrn(X02);
DigitalOut ledRed(X04);
InterruptIn btn(X01);
PwmOut piezo(X05);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial	pc(X11, X09); // tx, rx
#endif

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

// Bus definitions
Serial ioda1_serial(X06,X07);  // UART3 TX, RX

// ---------------------  Virtual IO  -------------------------------
MESSAGE_INPUT(handshake_in, INTEGER, {
	to_computer("[RECIEVED MESSAGE CLOUD] \"%i\" \n", arg1);
	ack_cloud = arg1;
});

MESSAGE_OUTPUT(handshake, INTEGER);


Thread state_monitor;
Ticker ioda1_monitor;
Ticker pager;
ioda ioda1;
ioda ioda2;


void warrning(){

	piezo.period(0.000366f);
	piezo.write(0.5f);

	ThisThread::sleep_for(500);

	piezo.write(0);

}

int calc_offset(uint32_t number){

	int offset = 1;

	while(number > 10){
		offset++;
		number = number/10;
	}

	return offset;
}

/* Function which defines display layout
* \param page_number - number of page to display
*/
void display_page(int page_number){

	glcd->clear();

	// display PAGE 1 / IODA 1
	if(page_number == 1){

				char *name = "IODA 1";
				glcd->drawstringPos(1,1,name);
				glcd->drawline(0, 9, 127, 9, 1);

				// IP ADDRESS
				char *ip_line = "IP: ";
				glcd->drawstringPos(1,START_LINE_LIST, ip_line);
				glcd->drawstringPos(128-(ioda1.ip.length()*CHAR_WIDTH),START_LINE_LIST,ioda1.ip.c_str());

				char str_buff[21];

				// UPTIME
				char *uptime_line = "Uptime: ";
				ioda1.compute_uptime();

				int d_off = calc_offset(ioda1.days);
				int h_off = calc_offset(ioda1.hours);
				int m_off = calc_offset(ioda1.min);

				glcd->drawstringPos(1,START_LINE_LIST + LINE_HEIGHT,uptime_line);
				sprintf(str_buff, "%d", ioda1.days);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH ,START_LINE_LIST + LINE_HEIGHT, 'd');
				sprintf(str_buff, "%d", ioda1.hours);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 ,START_LINE_LIST + LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH ,START_LINE_LIST + LINE_HEIGHT, 'h');
				sprintf(str_buff, "%d", ioda1.min);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8,START_LINE_LIST + LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8 + m_off*CHAR_WIDTH ,START_LINE_LIST + LINE_HEIGHT, 'm');

				// CPU TEMP
				char *cpu_temp = "CPU temp: ";
				glcd->drawstringPos(1,START_LINE_LIST + 2*LINE_HEIGHT,cpu_temp);
				sprintf(str_buff, "%2.2f", ioda1.CPU_temp);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + 2*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + 6*CHAR_WIDTH ,START_LINE_LIST + 2*LINE_HEIGHT, 'C');

				// VOLTAGE
				char *voltage = "Voltage: ";
				glcd->drawstringPos(1,START_LINE_LIST + 3*LINE_HEIGHT,voltage);
				sprintf(str_buff, "%2.2f", ioda1.voltage);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + 3*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + 6*CHAR_WIDTH ,START_LINE_LIST + 3*LINE_HEIGHT, 'V');

				// CONNECTED TIME
				char *connected_line = "Conn: ";
				ioda1.compute_connected();

				d_off = calc_offset(ioda1.cdays);
				h_off = calc_offset(ioda1.chours);
				m_off = calc_offset(ioda1.cmin);

				glcd->drawstringPos(1,START_LINE_LIST + 4*LINE_HEIGHT,connected_line);
				sprintf(str_buff, "%d", ioda1.cdays);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + 4*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH ,START_LINE_LIST + 4*LINE_HEIGHT, 'd');
				sprintf(str_buff, "%d", ioda1.chours);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 ,START_LINE_LIST + 4*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH ,START_LINE_LIST + 4*LINE_HEIGHT, 'h');
				sprintf(str_buff, "%d", ioda1.cmin);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8,START_LINE_LIST + 4*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8 + m_off*CHAR_WIDTH ,START_LINE_LIST + 4*LINE_HEIGHT, 'm');

	// Display PAGE 2 / IODA 2
	}else if(page_number == 2){

		// Reinitialize display - to avoid common problems with damaged layout
		glcd->begin();
		char *name = "IODA 2";
				glcd->drawstringPos(1,1,name);
				glcd->drawline(0, 9, 127, 9, 1);

				// IP ADDRESS
				char *ip_line = "IP: ";
				glcd->drawstringPos(1,START_LINE_LIST, ip_line);

				glcd->drawstringPos(25,START_LINE_LIST,ioda2.ip.c_str());

				char str_buff[21];

				// UPTIME
				char *uptime_line = "Uptime: ";
				ioda2.compute_uptime();

				int d_off = calc_offset(ioda2.days);
				int h_off = calc_offset(ioda2.hours);
				int m_off = calc_offset(ioda2.min);

				glcd->drawstringPos(1,START_LINE_LIST + LINE_HEIGHT,uptime_line);
				sprintf(str_buff, "%d", ioda2.days);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH ,START_LINE_LIST + LINE_HEIGHT, 'd');
				sprintf(str_buff, "%d", ioda2.hours);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 ,START_LINE_LIST + LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH ,START_LINE_LIST + LINE_HEIGHT, 'h');
				sprintf(str_buff, "%d", ioda2.min);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8,START_LINE_LIST + LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8 + m_off*CHAR_WIDTH ,START_LINE_LIST + LINE_HEIGHT, 'm');

				// CPU TEMP
				char *cpu_temp = "CPU temp: ";
				glcd->drawstringPos(1,START_LINE_LIST + 2*LINE_HEIGHT,cpu_temp);
				sprintf(str_buff, "%2.2f", ioda2.CPU_temp);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + 2*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + 6*CHAR_WIDTH ,START_LINE_LIST + 2*LINE_HEIGHT, 'C');

				// VOLTAGE
				char *voltage = "Voltage: ";
				glcd->drawstringPos(1,START_LINE_LIST + 3*LINE_HEIGHT,voltage);
				sprintf(str_buff, "%2.2f", ioda2.voltage);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + 3*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + 6*CHAR_WIDTH ,START_LINE_LIST + 3*LINE_HEIGHT, 'V');

				// CONNECTED TIME
				char *connected_line = "Conn: ";
				ioda2.compute_connected();

				d_off = calc_offset(ioda2.cdays);
				h_off = calc_offset(ioda2.chours);
				m_off = calc_offset(ioda2.cmin);

				glcd->drawstringPos(1,START_LINE_LIST + 4*LINE_HEIGHT,connected_line);
				sprintf(str_buff, "%d", ioda2.cdays);
				glcd->drawstringPos(COLUMN_OFFSET,START_LINE_LIST + 4*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH ,START_LINE_LIST + 4*LINE_HEIGHT, 'd');
				sprintf(str_buff, "%d", ioda2.chours);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 ,START_LINE_LIST + 4*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH ,START_LINE_LIST + 4*LINE_HEIGHT, 'h');
				sprintf(str_buff, "%d", ioda2.cmin);
				glcd->drawstringPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8,START_LINE_LIST + 4*LINE_HEIGHT,str_buff);
				glcd->drawcharPos(COLUMN_OFFSET + d_off*CHAR_WIDTH + 8 + h_off*CHAR_WIDTH + 8 + m_off*CHAR_WIDTH ,START_LINE_LIST + 4*LINE_HEIGHT, 'm');


	}

	// display graphic memmory
	glcd->display();

}


void change_page(){

	actual_page++;

	if (actual_page >= NUMBER_OF_PAGES+1){
		actual_page = 1;
	}

	display_page(actual_page);

}


/**
 * Thread function used for state indication
 */
void statemonitor_function() {

	while (1) {

		if(state_monitor_allowed){

			// Everything OK
			if((ioda2.state_cloud == OK) && (ioda2.state_serial == OK)) {
				ledGrn = 1;
			} else {
				ledGrn = 0;
			}

			// Cloud connecton
			if(ioda2.state_cloud == OK){
				ledOrn = 0;
			}else{
				ledOrn = !ledOrn;
			}

			// Serial connection
			if(ioda2.state_serial == OK){
				ledRed = 0;
			}else{
				ledRed = !ledRed;
			}
		}
		ThisThread::sleep_for(300);
	}
}

void test_liveness() {

	liveness_test = 1;
	to_computer("[LIVENESS TEST] triggered \n");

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


	//ledRed = 1;
	t.start();
	while (waiting < HANDSHAKE_TIMEOUT) {

		if (ack_cloud != 0) {
			get_ack = true;
			break;
		}

		waiting = t.read_ms();
		ThisThread::sleep_for(10);

	}

	t.stop();
	//ledRed = 0;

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

/**
 * Periodicaly called function to update status of IODA 2 and check if IODA 1 reported its state
 */
void serial_monitor_fnc(){

	// Update Ioda 2 status

	std::string s = Byzance::get_ip_address();
	ioda2.ip = s;
	Byzance::get_connected_time(&ioda2.connected_time);
	Byzance::get_uptime(&ioda2.uptime);
	Byzance::get_supply_voltage(&ioda2.voltage);
	Byzance::get_core_temp(&ioda2.CPU_temp);

	// Check if Ioda 1 reported its state
	if ((ioda2.state_serial == OK) && !reported){

		ioda2.state_serial = SERIAL_CONNECTION_ERROR;
		warrning_flag = 1;

	}else if (ioda2.state_serial == SERIAL_CONNECTION_ERROR && reported){
		ioda2.state_serial = OK;
	}

	// Reset ioda1 reported flag
	reported = 0;
}

/**
 *  Parse line read from serial
 */
void parse_line(){

	// Line format: words separate with ':'
	// if start with c -> command, s-> statuse

	// parse first word
	parser = strtok(buffer_copy,":");

	if (parser[0] == 'c'){

		to_computer("Incoming command from IODA1\n");
		to_computer("Not implemented yet\n");

	}else if(parser[0] == 's'){

		// Set reported flag
		reported = 1;

		if (ioda2.state_serial == SERIAL_CONNECTION_ERROR && reported){
				ioda2.state_serial = OK;
		}

		to_computer("[IODA 1] State reported\n");

		// Update status of Ioda 1
		parser = strtok(0,":");
		std::string s = parser;
		ioda1.ip = s;

		parser = strtok(0,":");
		ioda1.uptime = atoi(parser);
		ioda1.compute_uptime();

		parser = strtok(0,":");
		ioda1.connected_time = atoi(parser);

		parser = strtok(0,":");
		ioda1.voltage = atof(parser);

		parser = strtok(0,":");
		ioda1.CPU_temp = atof(parser);

		parser = strtok(0,":");
		int ioda1_se_state= atoi(parser);

		parser = strtok(0,":");
		int ioda1_cl_state = atoi(parser);

		to_computer("[IODA1] STATE reported: SERIAL : %d CLOUD: %d \n", ioda1_se_state, ioda1_cl_state);


		/* Ioda 1 tone warning
		if(ioda1_se_state == SERIAL_CONNECTION_ERROR && ioda1.state_serial == OK){
			warrning_flag = 1;
		}
		if(ioda1_cl_state == CLOUD_CONNECTION_ERROR && ioda1.state_cloud == OK){
			warrning_flag = 1;
		}
		*/


		ioda1.state_serial = ioda1_se_state;
		ioda1.state_cloud = ioda1_cl_state;

	}else{

		to_computer("Incoming line from IODA1 not recognised\n");

	}

}


// Function to read from serial
void rx_interrupt(){

	while((ioda1_serial.readable()) && ((buff_pointer < SERIAL_BUFFER_SIZE) && (complete_line == 0))){

		// Read char from serial
		c = ioda1_serial.getc();

		// detect end of line
		if ((c == '\n') && (complete_line == 0)){

			complete_line = 1;

		}else if (complete_line == 0) {

			buffer[buff_pointer] = c;
			buff_pointer++;

		}
	}
}


/**
 * Blinks with all LEDs, to prove, that main loop works
 */
void perform_livness_test(){

			state_monitor_allowed = 0;

			// Reinit display
			glcd->begin();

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

void init(){

	// Define display BUS
	PinName MOSI = X14;
	PinName MISO = X12;
	PinName CLK = X10;
	PinName A0 = X13;
	PinName RST = X12; //X11;
	PinName CS = X08; // X09;

	//New display instance
	glcd = new ST7565(MOSI, MISO, CLK, A0, RST, CS);

	// Init LCD and display graphical memmory
	glcd->begin();
	glcd->display();

	warrning();

	// Clear graphic memory and display blank page
	glcd->clear();

	ioda1_serial.baud(115200);
	ioda1_serial.attach(&rx_interrupt, Serial::RxIrq);

	btn.fall(&test_liveness);
	btn.mode(PullUp);

	// State monitor
	state_monitor.start(statemonitor_function);
	state_monitor.set_priority(osPriorityLow);

	// Serial monitor
	ioda1_monitor.attach(&serial_monitor_fnc, 60);
	pager.attach(&change_page,15);

}


void loop() {


	// Start test on button click
	if (liveness_test) {
		liveness_test = 0;
		perform_livness_test();
	}

	// Parse complete line recieved on serial line
	if (complete_line || (buff_pointer == (SERIAL_BUFFER_SIZE-1))){

		// Disable serial line interrupts
		//NVIC_DisableIRQ(USART3_IRQn);

		if (buff_pointer > 0){
			memcpy(&buffer_copy, &buffer, buff_pointer);
		}
		// Set buffer pointer
		complete_line = 0;
		buff_pointer = 0;

		// Enadble serial interrupts
		//NVIC_EnableIRQ(USART3_IRQn);

		// Send acknoledge and change flag to process line
		ioda1_serial.putc('!');

		// process line
		parse_line();

	}


	// Test cloud communication
	if (loop_cnt > 30){

		if(cloud_com_test() == -1){

			if (ioda2.state_cloud != CLOUD_CONNECTION_ERROR){
				ioda2.state_cloud = CLOUD_CONNECTION_ERROR;
				warrning_flag = 1;
			}

		}else{

			ioda2.state_cloud = OK;

		}

		loop_cnt = 0;
	}

	if(warrning_flag){
		warrning();
		warrning_flag = 0;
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
