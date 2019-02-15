#ifndef IODA_GENERAL_H
#define IODA_GENERAL_H

#include "mbed.h"

#include "ByzanceLogger.h"

#include <vector>
#include <string>

#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"
#include "ByzanceSpi.h"

#include "support_functions.h"
#include "struct_config_ioda.h"
#include "struct_wifi_module.h"
#include "struct_binary.h"
#include "ByzanceWorker.h"
#include "enum_netsource.h"
#include "enum_workerstate.h"
#include "BinManager.h"
#include "Configurator.h"
#include "MqttManager.h"
#include "RGBModule.h"
#include "mbed_events.h"

#include "Watchdog.h"

#define MAX_HOOK_IODAG3	10460631
#define MAX_HOOK_DEVICE 1758912

#define MAX_HOOK MAX_HOOK_IODAG3

/**
 * CONNECTION TYPE
 */
typedef enum
{
	SERVER_TYPE_NORMAL	= 0x00,
	SERVER_TYPE_BACKUP	= 0x01
} server_type_t;

#define SERVER_RETRY_NORMAL		10
#define SERVER_RETRY_BACKUP		2
#define SERVER_RETRY_REFUSE		3


// todo: možná taky vyhodit
class ByzanceSerializer;

class SerialProtocol;
class WirelessProtocol;

class EthernetInterface;
class ESP8266;
class Watchdog;


/** 
* \class Byzance
* \brief brief TO DO 
*
* Description TO DO 
*/
class Byzance {

	// grant access to protected functions
	// especially to stack informations
	friend class HTMLParser;

	public:

	/**********************************************
	 **********************************************
	 **********************************************
	 ***
	 ***      INIT AND DEINIT
	 ***
	 ***********************************************
	 ***********************************************
	 **********************************************/

	/** Initialize Byzance library
	 *
	 * Initialize Byzance library and run Byzance thread.
	 * Function is called automatically.
	 *
	 * \return 0 -> ok
	 * \return otherwise -> eror
	 */
	static Byzance_Err_TypeDef init();

	/** Deinitialize Byzance library
	 *
	 * Not implemented yet
	 *
	 * \return 0 -> ok
	 * \return otherwise -> eror
	 */
	static Byzance_Err_TypeDef deinit();

	/**
	 *
	 * Disable Byzance thread start in pre_init
	 *
	 */
	static bool set_disabled();

	/**
	 *
	 * Get Byzance thread state
	 *
	 * \return false	-> not disabled
	 * \return true		-> disabled
	 */
	static bool is_disabled();

	/**********************************************
	 **********************************************
	 **********************************************
	 ***
	 ***      Version getters
	 ***
	 ***********************************************
	 ***********************************************
	 **********************************************/

	/** Get version
	 *
	 * Get version
	 *
	 * \return version
	 */
	static Byzance_Err_TypeDef get_version(char *val);

	/** Get version major
	 *
	 * Get version major
	 *
	 * \return version major
	 */
	static Byzance_Err_TypeDef get_version_major(char* val);

	/** Get version minor
	 *
	 * Get version minor
	 *
	 * \return version minor
	 */
	static Byzance_Err_TypeDef get_version_minor(char* val);

	/** Get version patch
	 *
	 * Get version patch
	 *
	 * \return version patch
	 */
	static Byzance_Err_TypeDef get_version_patch(char* val);

	/**********************************************
	 **********************************************
	 **********************************************
	 ***
	 ***      CONFIGURATOR METHODS RELATED TO BOOTLOADER
	 ***
	 ***********************************************
	 ***********************************************
	 **********************************************/

	/** Get flashflag
	 *
	 * Get flashflag state
	 *
	 * \return flashflag
	 */
	static Byzance_Err_TypeDef get_flashflag(uint32_t *val);

	/** Get autobackup
	 *
	 * Get autobackup state
	 *
	 * \return autobackup
	 */
	static Byzance_Err_TypeDef get_autobackup(uint32_t *val);

	/** Get blreport
	 *
	 * Get blreport state
	 *
	 * \return blreport
	 */
	static Byzance_Err_TypeDef get_blreport(uint32_t *val);

	/** Get wdenable
	 *
	 * Get watchdog state
	 *
	 * \return wdenable
	 */
	static Byzance_Err_TypeDef get_wdenable(uint32_t *val);

	/** Get wdtime
	 *
	 * Get watchdog time
	 *
	 * \return wdtime
	 */
	static Byzance_Err_TypeDef get_wdtime(uint32_t *val);

	/** Get netsource
	 *
	 * Get netsource
	 *
	 * \return netsource
	 */
	static Byzance_Err_TypeDef get_netsource(uint32_t *val);

	// configured is always 1
	// launched is always 0

	/** Get alias
	 *
	 * Get alias set in Homer.
	 *
	 * \return ASCII alias
	 */
	static Byzance_Err_TypeDef get_alias(char *val);

	/** Reconnect
	 *
	 * Reconnect interval settings
	 *
	 * \return reconnect
	 */
	static Byzance_Err_TypeDef get_reconnect(uint32_t *val);

	/** Encryption
	 *
	 * Encryption settings
	 *
	 * \return encryption
	 */
	static Byzance_Err_TypeDef get_encryption(uint32_t *val);

	/** Webview
	 *
	 * Webview settings
	 *
	 * \return webview
	 */
	static Byzance_Err_TypeDef get_webview(uint32_t *val);

	/** Webport
	 *
	 * Webport settings
	 *
	 * \return webport
	 */
	static Byzance_Err_TypeDef get_webport(uint32_t *val);

	/** Get datetime
	 *
	 * Get UTC timestamp
	 * TODO: implement
	 *
	 * \return
	 */
	static Byzance_Err_TypeDef get_datetime(int *val);

	/** Get timeoffset
	 *
	 * Get previously stored time offset from UTC time
	 *
	 * \return time offset
	 */
	static Byzance_Err_TypeDef get_timeoffset(int *val);

	/** Get localtime
	 *
	 * Get local timestamp: datetime + timeoffset
	 * TODO: implement
	 *
	 * \return
	 */
	static Byzance_Err_TypeDef  get_localtime(time_t *val);

	/** Get localtime
	 *
	 * Get local timestamp: datetime + timeoffset
	 * TODO: implement
	 *
	 * \return
	 */
	static Byzance_Err_TypeDef get_localtime(struct tm *val);

	/** Get timesync
	 *
	 * Is time synchronized
	 *
	 * \return timesync
	 */
	static Byzance_Err_TypeDef get_timesync(uint32_t *val);

	/** Get lowpanbr
	 *
	 * Get Lowpanbr
	 *
	 * \return lowpanbr
	 */
	static Byzance_Err_TypeDef get_lowpanbr(uint32_t *val);

	/** Restart to bootloader
	 *
	 * Set restartbl flag -> stay in bootloader after restart
	 *
	 * \return 0 todo
	 */
	static Byzance_Err_TypeDef get_restartbl(uint32_t *val);

	/** Restart to bootloader
	 *
	 * Set restartbl flag -> stay in bootloader after restart
	 *
	 * \return 0 todo
	 */
	static Byzance_Err_TypeDef set_restartbl(uint32_t val = true);

	/**********************************************
	 **********************************************
	 **********************************************
	 ***
	 ***      MISCELLANIOUS METHODS
	 ***
	 ***********************************************
	 ***********************************************
	 **********************************************/

	/** Get revision
	 *
	 * Get hardware revision number
	 *
	 * \return revision
	 */
	static Byzance_Err_TypeDef get_revision(uint32_t *val);

	/** Uptime counter
	 *
	 * How long is device running from last restart
	 *
	 * \return uptime
	 */
	static Byzance_Err_TypeDef get_uptime(uint32_t* val);

	/** Connected time
	 *
	 * How long is device connected to the Byzance servers in current connection (in seconds)
	 *
	 * \return time
	 */
	static Byzance_Err_TypeDef get_connected_time(uint32_t* val);

	/** Connected time counter
	 *
	 * How many times was device connected to the Byzance servers from last restart
	 *
	 * \return time
	 */
	static Byzance_Err_TypeDef get_connected_counter(uint32_t* val);

	/** Get Full ID
	 *
	 * Get device's unique identifier
	 * Originally it's 96 bit long number
	 * In this function it's represented as 24 byte ASCII hex string
	 *
	 * \return Full ID
	 */
	static char* get_full_id();
	static Byzance_Err_TypeDef get_full_id(char* val);

	/** Value of supply voltage
	 *
	 * Get supply voltage as float number
	 *
	 * \return supply voltage
	 */
	static Byzance_Err_TypeDef get_supply_voltage(float* val);

	/** CPU vref internal voltage
	 *
	 * Get vref internal voltage
	 *
	 * \return voltage in volts
	 */
	static Byzance_Err_TypeDef get_vref_int(float* val);

	/** CPU core temp
	 *
	 * Get cpu core temp
	 *
	 * \return temperature in C
	 */
	static Byzance_Err_TypeDef get_core_temp(float* val);

	/** Server type - normal or backup
	 *
	 * Get server type
	 *
	 * \return 0 normal, 1 backup
	 */
	static int get_server_type();

	/** Start or stop LED module
	 *
	 * Attach LED module to be driven by Byzance thread, or disable it and use LEDs by yourself
	 *
	 * \param	state - true or false
	 * \return	none
	 */
	static void led_module(bool state);

	/**********************************************
	 **********************************************
	 **********************************************
	 ***
	 ***      CONNECTION RELATED METHODS
	 ***
	 ***********************************************
	 ***********************************************
	 **********************************************/

	/** Connect to Homer
	 *
	 * Start ethernet initialisation and run connect procedure to Homer.
	 * Function is called automatically after start
	 *
	 * \return 0 -> ok
	 * \return otherwise -> eror
	 */
	static Byzance_Err_TypeDef connect();

	/** Disconnect from Byzance servers
	 *
	 * Disconnect from Byzance servers.
	 * Not tested yet.
	 *
	 * \return TODO doplnit
	 */
	static Byzance_Err_TypeDef disconnect();

	/** Get network interface
	 *
	 * Get network interface
	 *
	 * \return interface
	 */
	static NetworkInterface** get_itf();

	/** Get IMSI
	 *
	 * Get SIM card International Mobile Subscriber Identity
	 *
	 * \return IMSI in ASCII format of 15 digits 
	 */
	static const char* get_imsi();


	/** Get ICCID 
	 *
	 * Get SIM card ICCID
	 *
	 * \return ICCID in ASCII format of 18 digits
	 */
	static const char* get_iccid();


	/** Get IP address
	 *
	 * Get IPv4 or IPv6 address
	 *
	 * \return IP address in ASCII format XXX:XXX:XXX:XXX
	 */
	static const char* get_ip_address();

	/** Get MAC address
	 *
	 * Get Ethernet/Wifi/LowPan MAC address
	 *
	 * \return MAC address in format XX:XX:XX:XX:XX:XX
	 */
	static const char* get_mac_address();

	/** Change in link layer
	 *
	 * Link layer was connected or disconnected
	 *
	 * \param Pointer to function to call
	 *
	 */
	static void attach_link_connection_changed(void (*function)(nsapi_connection_status_t));

	/** Change in link layer
	 *
	 * Link layer was connected or disconnected
	 *
	 * \param Pointer to object and member function to call
	 *
	 */
	template<typename T>
	void attach_link_connection_changed(T *object, void (T::*member)(nsapi_connection_status_t)) {
		_link_connection_changed_callback.attach(object, member);
	}

	/** Change in communication client (MQTT)
	 *
	 * Client could be
	 * - disconnected
	 * - connected and subscribed
	 *
	 * \param Pointer to function to call
	 *
	 */
	static void attach_client_connection_changed(void (*function)(client_status_t));

	/** Change in communication client (MQTT)
	 *
	 * Client could be
	 * - disconnected
	 * - connected and subscribed
	 *
	 * \param Pointer to object and member function to call
	 *
	 */
	template<typename T>
	static void attach_client_connection_changed(T *object, void (T::*member)(client_status_t)) {
		_client_connection_changed_callback.attach(object, member);
	}

	/** Firmware was updated
	 *
	 * Firmware has been updated callback
	 *
	 * \param current version
	 *
	 */
	static void attach_firmware_changed(void (*function)(char*));

	/** Firmware was updated
	 *
	 * Firmware has been updated callback
	 *
	 * \param current version
	 *
	 */
	template<typename T>
	static void attach_firmware_changed(T *object, void (T::*member)(char*)) {
		_firmware_changed_callback.attach(object, member);
	}

	/**********************************************
	 **********************************************
	 **********************************************
	 ***
	 ***      RESTART RELATED METHODS
	 ***
	 ***********************************************
	 ***********************************************
	 **********************************************/

	/** Restart device
	 *
	 * Restart device
	 *
	 * If it's pending and more time is required, restart can be postponed.
	 *
	 * \return none
	 */
	static void restart(time_t sec = 0);

	/** Postpone restart if it is pending
	 *
	 * Pending restart can be determined from restart_pending() function
	 * of in appropriate callback.
	 *
	 * If it's pending and more time is required, restart can be postponed.
	 *
	 * \return none
	 */
	static void restart_postpone(time_t sec);

	/** Restart is pending?
	 *
	 * Check if software restart is scheduled.
	 *
	 * \return 0 if its not scheduled
	 * \return otherwise number of seconds remaining to restart
	 */
	static time_t restart_pending();

	/** Restart will follow callback
	 *
	 * If restart is scheduled, this callback will be automatically called.
	 *
	 * \param pointer to function to be called
	 *
	 */
	static void attach_restart_follows(void (*function)(void));

	/** Restart will follow callback
	 *
	 * If restart is scheduled, this callback will be automatically called.
	 *
	 * \param pointer to object and member function to be called
	 *
	 */
	template<typename T>
	static void attach_restart_follows(T *object, void (T::*member)(void)) {
		_restart_follows_callback.attach(object, member);
	}

	/** Binary is busy
	 *
	 * Callback is called when binary is busy
	 * It coud be during update, upload, erase...
	 *
	 * \param pointer to function to be called
	 *
	 */
	static void attach_bin_busy(void (*function)(bool));

	/** Binary is busy
	 *
	 * Callback is called when binary is busy
	 * It coud be during update, upload, erase...
	 *
	 * \param pointer to function to be called
	 *
	 */
	template<typename T>
	static void attach_bin_busy(T *object, void (T::*member)(bool)) {
		_bin_busy_callback.attach(object, member);
	}
  
    /** get_stack_size
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static uint32_t get_stack_size(void);

    /** get_free_stack
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static uint32_t get_free_stack(void);

    /** get_used_stack
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static uint32_t get_used_stack(void);

    /** get_max_stack
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static uint32_t get_max_stack(void);

    /** get_state
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static Thread::State get_state(void);

    /** get_priority
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static osPriority get_priority(void);

    /** is_connected_link
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static bool is_connected_link(void);

    /** is_connected_client
     *
     * TODO add long description
     *
     * \return TODO doplnit
     */
    static bool is_connected_client(void);

    static uint8_t get_cpuload();

    static bool is_restart_pending();

    static void feed_watchdog();

protected:

    static Thread*				_thread_byzance;
    static char*				_macaddr;
    static ExtMem*				_extmem;
    static IntMem*				_intmem;
    static NetworkInterface*	_itf;

    static ByzanceSpi*			_spi;

    static bool 				_byzance_disabled;

    static bool 				_firmware_changed;

    static int					_server_failed;
    static int					_server_refused;

    static server_type_t	_server_type;

    /**
     *	RTOS thread
     */
    static void _thread_byzance_function();

    /**
     * processes handle function
     */
    static void _byzance_processes();

    /** _restart_follows
	*	
    */
    static void _restart_follows();

    /*
     * Bin is busy - internal function
     */
    static void _bin_busy(bool busy);

	/** _client_msg_thrown
	*
	* \param 
	* \return
	*/
    static void _client_msg_thrown(uint32_t code);
	
	/** _client_msg_rcvd
	*
	* \param
	* \return
	*/
    static void _client_msg_rcvd(void);

	/** _client_connection_change
	*
	* \param
	* \return
	*/
    static void _client_connection_change(client_status_t status);

	/** itf_status_changed
	*
	* \param
	* \return
	*/
	static void itf_status_changed(nsapi_event_t evt, intptr_t i);
	
	/** some configuration has changed
	*
	* \param
	* \return
	*/
	static void _configuration_changed(void);

    static bool _link_connection_enabled;
    //static bool _link_connected;
    //static bool _client_connected;

    static nsapi_connection_status_t _link_status;

    // aktualni stav clienta
    static client_status_t		_client_status;

    // zmena stavu pripojeni linkove vrstvy (ETH/WIFI)
    static Callback<void(nsapi_connection_status)>		_link_connection_changed_callback;

    static bool	_client_connection_enabled;

    // zmena stavu pripojeni MQTT vrstvy
    static Callback<void(client_status_t status)>		_client_connection_changed_callback;

    // firmware version changed
    static Callback<void(char*)>		_firmware_changed_callback;

    static void _callback_binmgr_state_changed(bin_component_t comp, bin_state_t state);

    // internal restart pending callback
    static Callback<void(void)>		_restart_follows_callback;

    // bin is busy callback
    static Callback<void(bool)>		_bin_busy_callback;

    static void _update_rgb_module();

    static bool _rgb_module_enabled;

    static RGBModule *_rgb_module;

    static EventQueue _queue;

    static void _receive_msg_event();

    static void _client_connection_change_event(client_status_t status);

    static void _itf_status_changed_event(nsapi_event_t evt, intptr_t i);

    static void _client_connect_event();

    static void _link_up_event();

    static void _link_down_event();

    static void _link_connect_event();

    static void _mqtt_blink_event();

    static void _second_timer_event();

    static void 		_restart_event(time_t time);

    static void			_do_restart();

    static void 		_idle_hook_func();

    static time_t		_uptime;

    static time_t		_connected_time;

    static time_t		_connected_counter;

    static uint32_t 	_hook_cnt;

    static uint8_t 		_cpu_load;

    static int			_restart_event_id;

    static bool 		_restart_pending;

    static bool			_nwk_device_error;

    static Ticker		_ticker;

    static char 		_full_id[32];

    static time_t		_time_to_restart;

    static bool			_bin_is_busy;

private:
    /*
     * Private constructor and destructor
     */
    Byzance() {};
    ~Byzance() {};
};

#endif /* IODA_GENERAL_H */
