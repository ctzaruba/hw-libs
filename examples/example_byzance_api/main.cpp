#include "byzance.h"

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

char tmpc;
uint32_t tmp32;
int tmpi;
float tmpf;
struct tm tmstr;
time_t val;

/*
 * Prototyp, který bude vybírat, kam se konzole vypisuje
 */
void to_computer(const char* format, ...);

// speciální funkce, do které program skočí dřív než do initu
// slouží hlavně k zapnutí ByzanceLoggeru, aby se mohly logovat i hlášky z Byzance::init a connect
void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_DEBUG);
	ByzanceLogger::enable_prefix(false);

}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	char read_buff[64];

	/*
	 * version getters
	 */
	Byzance::get_version(read_buff);
	to_computer("main: version: %s\n", read_buff);

	/*
	 * things from configurator
	 */
	Byzance::get_flashflag(&tmp32);
	to_computer("main: flashflag: %d\n", tmp32);

	Byzance::get_autobackup(&tmp32);
	to_computer("main: autobackup: %d\n", tmp32);

	Byzance::get_blreport(&tmp32);
	to_computer("main: blreport: %d\n", tmp32);

	Byzance::get_wdenable(&tmp32);
	to_computer("main: wdenable: %d\n", tmp32);

	Byzance::get_wdtime(&tmp32);
	to_computer("main: wdtime: %d\n", tmp32);

	Byzance::get_netsource(&tmp32);
	to_computer("main: netsource: \n", tmp32);

	// configured is always 1
	// launched is always 0

	Byzance::get_alias(read_buff);
	to_computer("main: alias: %s\n", read_buff);

	Byzance::get_reconnect(&tmp32);
	to_computer("main: reconnect: %d\n", tmp32);

	Byzance::get_encryption(&tmp32);
	to_computer("main: encryption: %d\n", tmp32);

	Byzance::get_webview(&tmp32);
	to_computer("main: webview: %d\n", tmp32);

	Byzance::get_webport(&tmp32);
	to_computer("main: webport: %u\n", tmp32);

	Byzance::get_timeoffset(&tmpi);
	to_computer("main: timeoffset: %d\n", tmpi);

	Byzance::get_datetime(&tmpi);
	to_computer("main: datetime: %d\n", tmpi);

	Byzance::get_localtime(&val);
	to_computer("main: localtime (int): %d\n", val);

	Byzance::get_localtime(&tmstr);
	to_computer("main: localtime (struct tm):%2d:%2d:%2d\n",tmstr.tm_hour%24,tmstr.tm_min, tmstr.tm_sec);


	Byzance::get_timesync(&tmp32);
	to_computer("main: timesync: %d\n", tmp32);

	Byzance::get_lowpanbr(&tmp32);
	to_computer("main: lowpanbr: %d\n", tmp32);

	Byzance::get_restartbl(&tmp32);
	to_computer("main: restartbl: %d\n", tmp32);

	/*
	 * miscellanious methods
	 */
	Byzance::get_revision(&tmp32);
	to_computer("main: revision: 0x%08X\n", tmp32);

	Byzance::get_uptime(&tmp32);
	to_computer("main: uptime: %d\n", tmp32);

	Byzance::get_connected_time(&tmp32);
	to_computer("main: connected: %d\n", tmp32);

	Byzance::get_full_id(read_buff);
	to_computer("main: full_id: %s\n", read_buff);

	Byzance::get_supply_voltage(&tmpf);
	to_computer("main: supply_voltage: %f\n", tmpf);

	Byzance::get_vref_int(&tmpf);
	to_computer("main: vref_int: %f\n", tmpf);

	Byzance::get_core_temp(&tmpf);
	to_computer("main: core_temp: %f\n", tmpf);

}

void loop(){

/*
	#if BYZANCE_OVER_USB
		to_computer("running over USB\n");
	#else
		to_computer("running over SERIAL\n");
	#endif

	to_computer("ip=%s\n", Byzance::get_ip_address());
	ThisThread::sleep_for(500);

	Byzance::get_supply_voltage(&tmpf);
	to_computer("main: supply_voltage: %f\n", tmpf);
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



