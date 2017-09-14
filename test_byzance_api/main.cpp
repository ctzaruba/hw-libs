#include "byzance.h"

#define BYZANCE_OVER_USB 1

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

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

	ByzanceLogger::set_level(LOGGER_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);
}

void init(){

	to_computer("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
	to_computer("Version = %c%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
	to_computer("Waiting for init...\n");
	to_computer("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	uint32_t tmp32;
	float tmpf;
	char read_buff[64];

#ifdef NOT_WORKING_YET
	/*
	 * things from configurator
	 */
	Byzance::get_flashflag(&tmp32);
	to_computer("main: flashflag: \n", tmp32);

	Byzance::get_autobackup(&tmp32);
	to_computer("main: autobackup: \n", tmp32);

	Byzance::get_blreport(&tmp32);
	to_computer("main: blreport: \n", tmp32);

	Byzance::get_wdenable(&tmp32);
	to_computer("main: wdenable: \n", tmp32);

	Byzance::get_wdtime(&tmp32);
	to_computer("main: wdtime: \n", tmp32);

	Byzance::get_netsource(&tmp32);
	to_computer("main: netsource: \n", tmp32);

	// configured is always 1
	// launched is always 0

	Byzance::get_alias(read_buff);
	to_computer("main: alias: %s\n", read_buff);

	Byzance::get_trusted(&tmp32);
	to_computer("main: trusted: \n", tmp32);

	Byzance::get_backuptime(&tmp32);
	to_computer("main: backuptime: \n", tmp32);

	Byzance::get_webview(&tmp32);
	to_computer("main: webview: \n", tmp32);

	Byzance::get_webport(&tmp32);
	to_computer("main: webport: \n", tmp32);

	Byzance::get_timeoffset(&tmp32);
	to_computer("main: timeoffset: \n", tmp32);

	Byzance::get_timesync(&tmp32);
	to_computer("main: timesync: \n", tmp32);

	Byzance::get_lowpanbr(&tmp32);
	to_computer("main: lowpanbr: \n", tmp32);

	Byzance::get_restartbl(&tmp32);
	to_computer("main: restartbl: \n", tmp32);

	Byzance::get_revision(&tmp32);
	to_computer("main: revision: \n", tmp32);

	/*
	 * miscellanious methods
	 */
	Byzance::get_revision(&tmp32);
	to_computer("main: revision: \n", tmp32);

	Byzance::get_uptime(&tmp32);
	to_computer("main: uptime: \n", tmp32);

	Byzance::get_full_id(read_buff);
	to_computer("main: full_id: \n", read_buff);

	Byzance::get_supply_voltage(&tmpf);
	to_computer("main: supply_voltage: \n", tmp32);
#endif

}

void loop(){

	#if BYZANCE_OVER_USB
		to_computer("running over USB\n");
	#else
		pc.printf("running over SERIAL\n");
	#endif

	to_computer("ip=%s\n", Byzance::get_ip_address());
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



