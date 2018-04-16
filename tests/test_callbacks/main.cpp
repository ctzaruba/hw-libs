/*
 * na začátku vždy musí být tento řádek
 */
#include "byzance.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);
void change_link(bool state);
void change_client(bool state);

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

nsapi_connection_status state_link;
client_status_t state_client;

Timer timer_link;
Timer timer_client;

void change_link(nsapi_connection_status status){

	switch(status){
	case NSAPI_STATUS_LOCAL_UP:
		to_computer("LINK:  \t > state changed to LOCAL_UP\n");
		break;
	case NSAPI_STATUS_GLOBAL_UP:
		to_computer("LINK:  \t > state changed to GLOBAL_UP\n");
		break;
	case NSAPI_STATUS_DISCONNECTED:
		to_computer("LINK:  \t > state changed to DISCONNECTED\n");
		break;
	case NSAPI_STATUS_CONNECTING:
		to_computer("LINK:  \t > state changed to CONNECTING\n");
		break;
	}

	state_link = status;

	timer_link.reset();

}

void change_client(client_status_t status){

	switch(status){
	case CLIENT_CONNECTION_STATUS_DISCONNECTED:
		to_computer("CLIENT:\t > state changed to DISCONNECTED\n");
		break;
	case CLIENT_CONNECTION_STATUS_CONNECTING:
		to_computer("CLIENT:\t > state changed to CONNECTING\n");
		break;
	case CLIENT_CONNECTION_STATUS_CONNECTED:
		to_computer("CLIENT:\t > state changed to CONNECTED\n");
		break;
	case CLIENT_CONNECTION_STATUS_SUBSCRIBED:
		to_computer("CLIENT:\t > state changed to SUBSCRIBED\n");
		break;
	case CLIENT_CONNECTION_STATUS_REFUSED:
		to_computer("CLIENT:\t > state changed to REFUSED\n");
		break;
	case CLIENT_CONNECTION_STATUS_FAILED:
		to_computer("CLIENT:\t > state changed to FAILED\n");
		break;
	}

	state_client = status;

	timer_client.reset();

}


/*
 * Hlavní programová smyčka
 */
void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	Byzance::attach_link_connection_changed(&change_link);
	Byzance::attach_client_connection_changed(&change_client);

	timer_link.start();
	timer_client.start();

}

void loop() {

	/*
	switch(state_link){
	case NSAPI_STATUS_LOCAL_UP:
		to_computer("LINK:  \t state = LOCAL_UP\n");
		break;
	case NSAPI_STATUS_GLOBAL_UP:
		to_computer("LINK:  \t state = GLOBAL_UP\n");
		break;
	case NSAPI_STATUS_DISCONNECTED:
		to_computer("LINK:  \t state = DISCONNECTED\n");
		break;
	case NSAPI_STATUS_CONNECTING:
		to_computer("LINK:  \t state = CONNECTING\n");
		break;
	default:
		to_computer("LINK:  \t state = ERROR\n");
	}

	switch(state_client){
	case CLIENT_CONNECTION_STATUS_DISCONNECTED:
		to_computer("CLIENT:\t state = DISCONNECTED\n");
		break;
	case CLIENT_CONNECTION_STATUS_CONNECTING:
		to_computer("CLIENT:\t state = CONNECTING\n");
		break;
	case CLIENT_CONNECTION_STATUS_CONNECTED:
		to_computer("CLIENT:\t state = CONNECTED\n");
		break;
	case CLIENT_CONNECTION_STATUS_SUBSCRIBED:
		to_computer("CLIENT:\t state = SUBSCRIBED\n");
		break;
	case CLIENT_CONNECTION_STATUS_REFUSED:
		to_computer("CLIENT:\t state = REFUSED\n");
		break;
	case CLIENT_CONNECTION_STATUS_FAILED:
		to_computer("CLIENT:\t state = FAILED\n");
		break;
	default:
		to_computer("CLIENT:\t state = ERROR\n");
	}
	*/

	Thread::wait(500);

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
