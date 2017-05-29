#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#ifndef _BYZANCE_PADAWAN_H
#define _BYZANCE_PADAWAN_H

#include "mbed.h"
#include "Sender.h"
#include "ByzanceCore.h"
#include "ByzanceWorker.h"
#include "ByzanceMacros.h"
#include "support_functions.h"
#include "ProtocolDefinitions.h"
#include "ByzanceWorker.h"
#include "Watchdog.h"
#include "ByzanceSpi.h"
#include "byzance_debug.h"

#include "DeviceG2_binary_routines.h"

/*
 * vypíše příchozí nebo odchozí json do konzole
 *
 * TODO: zahodit, prepsat podle new debug standardu a zkontrolovat
 */
#define ENABLE_JSON_CONSOLE				0




#ifndef BYZANCE_DEVICE_DEBUGGING
#define BYZANCE_DEVICE_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if BYZANCE_DEVICE_DEBUGGING
	#if BYZANCE_DEVICE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BYZANCE_DEVICE_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BYZANCE_DEVICE_LOG(...);			{}
	#endif

	#if BYZANCE_DEVICE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BYZANCE_DEVICE_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BYZANCE_DEVICE_ERROR(...);			{}
	#endif

	#if BYZANCE_DEVICE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BYZANCE_DEVICE_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BYZANCE_DEVICE_WARNING(...);		{}
	#endif

	#if BYZANCE_DEVICE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BYZANCE_DEVICE_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BYZANCE_DEVICE_INFO(...);			{}
	#endif

	#if BYZANCE_DEVICE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BYZANCE_DEVICE_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BYZANCE_DEVICE_DEBUG(...);			{}
	#endif

	#if BYZANCE_DEVICE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BYZANCE_DEVICE_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BYZANCE_DEVICE_TRACE(...);			{}
	#endif

#else
	#define BYZANCE_DEVICE_LOG(...);				{}
	#define BYZANCE_DEVICE_ERROR(...);				{}
	#define BYZANCE_DEVICE_WARNING(...);			{}
	#define BYZANCE_DEVICE_INFO(...);				{}
	#define BYZANCE_DEVICE_DEBUG(...);				{}
	#define BYZANCE_DEVICE_TRACE(...);				{}
#endif




#include <vector>
#include <string>

// todo: možná taky vyhodit
class Sender;
class Watchdog;

class Byzance {

public:

    /** Init
     *
     * TODO add long description
     */
    static void init();

    /** Byzance_Err_TypeDef connect
     *
     * TODO add long description
     */
	static Byzance_Err_TypeDef connect();

	/** Byzance_Err_TypeDef disconnect
     *
     * TODO add long description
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

    //static void device_incomming_message(char* pcTopicName,  uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);

    /** device_incomming_message
     *
     * TODO add long description
     *
     * @param topic_name TODO doplnit
     * @param payload TODO doplnit
     */
    static void device_incomming_message(string topic_name, string payload);

    /** device_outcomming_message
     *
     * TODO add long description
     *
     * @param pcTopicName TODO doplnit
     * @param usTopicLen TODO doplnit
     * @param pcPayload TODO doplnit
     * @param usPayloadLen TODO doplnit
     */
    static void device_outcomming_message(char *pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen);

    static Watchdog		*_wd;
    static ByzanceSpi	*_spi;

    static bool			_bin_transfered;
    static uint8_t 		_bin_type;
    static uint32_t 	_bin_size;

    /**
     * @param get_stack_size TODO doplnit
     */
    static uint32_t get_stack_size(void);

    /**
     * @param get_free_stack TODO doplnit
     */
    static uint32_t get_free_stack(void);

    /**
     * @param get_used_stack TODO doplnit
     */
    static uint32_t get_used_stack(void);

    /**
     * @param get_max_stack TODO doplnit
     */
    static uint32_t get_max_stack(void);

    /**
     * @param none
     */
    static Thread::State get_state(void);

    /**
     * @param get_priority TODO doplnit
     */
    static osPriority get_priority(void);


    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    static void attach_connection_change(void (*function)(bool));

    /** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    template<typename T>
    void attach_connection_change(T *object, void (T::*member)(bool)) {
    	_client_connection_change_callback.attach(object, member);
    }

protected:
    static IntMem		*_intmem;
    static Thread		*_thread_byzance;

	static void _thread_byzance_function();

    /*
     * Příchozí a odchozí buffery pro Viktorův protokol
     */
    static MqttBuffer *_incomming_protocol_buffer;
    static MqttBuffer *_outcomming_protocol_buffer;

    static void _callback_rx_finished(const message_struct * msg);
    static void _callback_tx_finished(const message_struct * msg);
    static void _callback_rx_long_data(int32_t data_len);
    static void _callback_rx_long_part(void);
    static void _callback_overflow(uint8_t type);
    static void _callback_tx_failed(uint8_t type, message_struct * msg);
    static void _callback_connection_change(int16_t value);
    static void _callback_binary_transfered(uint8_t value);


    static void _process_update(uint8_t binary_type);

    static Callback<void(bool)> _client_connection_change_callback;

private:
    Byzance() {};
    ~Byzance() {};
};

#endif /* _BYZANCE_PADAWAN_H */

#endif /* TARGETS DEFINE*/
