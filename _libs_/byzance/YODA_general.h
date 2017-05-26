#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_GENERAL_H
#define YODA_GENERAL_H

#include "mbed.h"

#include "ByzanceLogger.h"
#include "ProtocolDefinitions.h"

#include <vector>
#include <string>

#include "ExtMem.h"
#include "IntMem.h"
#include "extmem_config.h"
#include "intmem_config.h"
#include "ByzanceSpi.h"
#include "Sender.h"
#include "DevList.h"

#include "support_functions.h"
#include "MqttBuffer.h"
#include "struct_config_yoda.h"
#include "struct_wifi_module.h"
#include "struct_binary.h"
#include "YODA_backup_firmware.h"
#include "ByzanceWorker.h"
#include "enum_netsource.h"
#include "enum_workerstate.h"

#ifndef BYZANCE_DEBUGGING_LEVEL
#define BYZANCE_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if BYZANCE_DEBUGGING
	#if BYZANCE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BYZANCE_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BYZANCE_LOG(...);		{}
	#endif

	#if BYZANCE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BYZANCE_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BYZANCE_ERROR(...);		{}
	#endif

	#if BYZANCE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BYZANCE_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BYZANCE_WARNING(...);	{}
	#endif

	#if BYZANCE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BYZANCE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BYZANCE_INFO(...);	{}
	#endif

	#if BYZANCE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BYZANCE_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BYZANCE_DEBUG(...);		{}
	#endif

	#if BYZANCE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BYZANCE_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BYZANCE_TRACE(...);		{}
	#endif

#else
	#define BYZANCE_LOG(...);		{}
	#define BYZANCE_ERROR(...);		{}
	#define BYZANCE_WARNING(...);	{}
	#define BYZANCE_INFO(...);		{}
	#define BYZANCE_DEBUG(...);		{}
	#define BYZANCE_TRACE(...);		{}
#endif
              
#include "Watchdog.h"

/*
 * vypíše příchozí nebo odchozí json do konzole
 */
#define ENABLE_JSON_CONSOLE							0

/*
 * vypíše mqtt topic, do kterého to skočilo do konzole
 */
#define ENABLE_TOPIC_REPORTING						1

// todo: možná taky vyhodit
class ByzanceSerializer;

class SerialProtocol;
class WirelessProtocol;

class EthernetInterface;
class Sender;

class ESP8266;
class Watchdog;


class Byzance {

	public:

	/** Initializing Byzance library
     *
     * Popisek inicializace Byzance knihovny. Much wow
     *
     * @return TODO doplnit
     */
	static Byzance_Err_TypeDef init();

	/** Connecting to Homer
	 *
	 * TODO add long description
	 *
	 * @return TODO doplnit
	 */
	static Byzance_Err_TypeDef connect();

    /** TODO add brief
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static const char* get_ip_address();

	/** TODO add brief
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static const char* get_mac_address();

	/** TODO add brief
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static bool get_trusted();

    /** TODO add brief
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static Byzance_Err_TypeDef disconnect();

    /** TODO add brief
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static void restart_postpone(time_t sec);

    /** TODO add brief
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
	static time_t restart_pending();
   
	/** TODO add brief
	 *
	 * @param	state
	 */
	static void led_module(bool state);

	/*
	 * Outputs functions
	 */

	 /** digital_output_set_value
	  *
	  * TODO add long description
	  *
	  * @param name TODO doplnit
	  * @param value TODO doplnit
	  */
    static void digital_output_set_value(const char *name, bool value);

    /** analog_output_set_value
     *
     * TODO add long description
     *
     * @param name TODO doplnit
     * @param value TODO doplnit
     */
    static void analog_output_set_value(const char *name, float value);

    /** message_output_set_value
     *
     * TODO add long description
     *
     * @param name TODO doplnit
     * @param serializer TODO doplnit
     */
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);

    //static void device_incomming_message(char* fullID, uint8_t* msg);

    /*
     * Objects pointers
     * TODO: zatim jsou public, aby se do nich dalo hrabat odkudkoliv
     * TODO: vyrobit třídu Context, která bude instance spravovat a vracet vždy pointer na inicializovanou věc, co potřebuju
     */

    static Thread				*_thread_byzance;
    static char					*_macaddr;
    static ExtMem				*_extmem;
    static IntMem				*_intmem;
    static EthernetInterface	*_eth;
    static ESP8266				*_wifi;

    static Watchdog				*_wd;
    static ByzanceSpi			*_spi;

	static struct_config_yoda	_config;

    /** get_stack_size
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
    static uint32_t get_stack_size(void);

    /** get_free_stack
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
    static uint32_t get_free_stack(void);

    /** get_used_stack
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
    static uint32_t get_used_stack(void);

    /** get_max_stack
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
    static uint32_t get_max_stack(void);

    /** get_state
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
    static Thread::State get_state(void);

    /** get_priority
     *
     * TODO add long description
     *
     * @return TODO doplnit
     */
    static osPriority get_priority(void);

    // zmena pripojeni linkove vrstvy
    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    static void attach_link_connection_changed(void (*function)(bool));

    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    template<typename T>
    void attach_link_connection_changed(T *object, void (T::*member)(bool)) {
    	_link_connection_changed_callback.attach(object, member);
    }

    // zmena pripojeni MQTT clienta
    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    static void attach_client_connection_changed(void (*function)(bool));

    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    template<typename T>
    static void attach_client_connection_changed(T *object, void (T::*member)(bool)) {
    	_client_connection_changed_callback.attach(object, member);
    }

    // zmena pripojeni MQTT clienta
    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    static void attach_byzance_state_changed(void (*function)(State_t));

    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    template<typename T>
    static void attach_byzance_state_changed(T *object, void (T::*member)(State_t)) {
    	_byzance_state_changed_callback.attach(object, member);
    }

    // software request for restart
    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    static void attach_restart_follows(void (*function)(void));

    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    template<typename T>
    static void attach_restart_pending(T *object, void (T::*member)(void)) {
    	_restart_follows_callback.attach(object, member);
    }


protected:


    /*
     *	RTOS thread
     */
    static void _thread_byzance_function();

    /*
     * Start firmware backup routine and report to Homer
     */
    static void _start_backup();

    /*
     * Finish firmware backup routine and report to Homer
     */
    static void _finish_backup();

    /*
     * processes handle function
     */
    static void _byzance_processes();

    /*

     */
    static void _restart_follows();


    /*
     * Callbacky z protokolu
     */
    static void _callback_rx_finished(const message_struct * msg);
    static void _callback_tx_finished(const message_struct * msg);
    static void _callback_rx_long_data(int32_t data_len);
    static void _callback_rx_long_part(void);
    static void _callback_overflow(uint8_t type);
    static void _callback_tx_failed(uint8_t type, message_struct * msg);
    static void _callback_new_device_found(char * pcFullID);

	static void _callback_worker_state_changed(WorkerState_t state);

    static void _client_msg_thrown(uint32_t code);
    static void _client_connection_change(bool connected);

    static bool _link_connection_enabled;
    static bool _link_connected;
    static bool _client_connected;

    // used for backup procedure
    static uint32_t _backup_index;  	// current part
    static uint32_t _backup_counter;	// number of all parts

    // zmena stavu pripojeni linkove vrstvy (ETH/WIFI)
    static Callback<void(bool)>		_link_connection_changed_callback;

    // zmena stavu pripojeni MQTT vrstvy
    static Callback<void(bool)>		_client_connection_changed_callback;

    // internal Byzance state has changed
    static Callback<void(State_t)>	_byzance_state_changed_callback;

    // internal restart pending callback
    static Callback<void(void)>		_restart_follows_callback;


private:
    /*
     * Private constructor and destructor
     */
    Byzance() {};
    ~Byzance() {};
};

#endif /* YODA_GENERAL_H */

#endif /* TARGETS DEFINED */
