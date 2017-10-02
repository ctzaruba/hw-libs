#ifndef MQTTMANAGER_H
#define MQTTMANAGER_H

#include "mbed.h"

#include "ExtMem.h"

#include "struct_mqtt.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"
#include "StructRoutines.h"

typedef enum{
	MQTT_NORMAL,
	MQTT_BACKUP
} mqtt_type_t;

typedef enum : int {
	MQTTMGR_OK					= 0,
	MQTTMGR_ERROR_MEMORY 		= -1,
	MQTTMGR_ERROR_FAILED 		= -2,
	MQTTMGR_ERROR_BUSY			= -3,
	MQTTMGR_ERROR_UNINITIALISED = -4,
} mqttmgr_error_t;

#define MQTTMANAGER_DEFAULT_TIMEOUT	100

#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) || \
	defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)

#define MQTTMANAGER_MUTEX_DEFINITION_H

#define MQTTMANAGER_MUTEX_DEFINITION_C

#define	MQTTMANAGER_MUTEX_LOCK

#define	MQTTMANAGER_MUTEX_UNLOCK

#else

#define MQTTMANAGER_MUTEX_DEFINITION_H	static Mutex _lock

#define MQTTMANAGER_MUTEX_DEFINITION_C	Mutex	MqttManager::_lock

#define	MQTTMANAGER_MUTEX_LOCK \
	if(_lock.lock(ms)!=osOK){\
		MQTTMANAGER_ERROR("mqttmgr: mutex lock error\n");\
		return MQTTMGR_ERROR_BUSY;\
	}\

#define	MQTTMANAGER_MUTEX_UNLOCK _lock.unlock()

#endif

#define MQTTMANAGER_INIT_CHECK 	if(!_initialised){\
	MQTTMANAGER_ERROR("mqttmgr: trying to get/set config but Configurator is not initiased yet\n", rc);\
	return MQTTMGR_ERROR_UNINITIALISED;\
	}\

#ifndef MQTTMANAGER_DEBUGGING
#define MQTTMANAGER_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
extern void bootloader_print(const char* format, ...);
#endif

/*
 * determine log destination
 */
#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_LOG bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_LOG ByzanceLogger::log
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_ERROR bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_ERROR ByzanceLogger::error
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_WARNING bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_WARNING ByzanceLogger::warning
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_INFO bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_INFO ByzanceLogger::info
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_DEBUG bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_DEBUG ByzanceLogger::debug
#endif

#if defined(TARGET_BYZANCE_YODAG3E_BOOTLOADER)
	#define INTERFACE_TRACE bootloader_print
#elif defined(TARGET_BYZANCE_YODAG3E)
	#define INTERFACE_TRACE ByzanceLogger::trace
#endif

#if MQTTMANAGER_DEBUGGING
	#if MQTTMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define MQTTMANAGER_LOG(...);			INTERFACE_LOG(__VA_ARGS__);
	#else
		#define MQTTMANAGER_LOG(...);			{}
	#endif

	#if MQTTMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define MQTTMANAGER_ERROR(...);			INTERFACE_ERROR(__VA_ARGS__);
	#else
		#define MQTTMANAGER_ERROR(...);			{}
	#endif

	#if MQTTMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define MQTTMANAGER_WARNING(...);		INTERFACE_WARNING(__VA_ARGS__);
	#else
		#define MQTTMANAGER_WARNING(...);		{}
	#endif

	#if MQTTMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define MQTTMANAGER_INFO(...);			INTERFACE_INFO(__VA_ARGS__);
	#else
		#define MQTTMANAGER_INFO(...);			{}
	#endif

	#if MQTTMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define MQTTMANAGER_DEBUG(...);			INTERFACE_DEBUG(__VA_ARGS__);
	#else
		#define MQTTMANAGER_DEBUG(...);			{}
	#endif

	#if MQTTMANAGER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define MQTTMANAGER_TRACE(...);			INTERFACE_TRACE(__VA_ARGS__);
	#else
		#define MQTTMANAGER_TRACE(...);			{}
	#endif

#else
	#define MQTTMANAGER_LOG(...);				{}
	#define MQTTMANAGER_ERROR(...);				{}
	#define MQTTMANAGER_WARNING(...);			{}
	#define MQTTMANAGER_INFO(...);				{}
	#define MQTTMANAGER_DEBUG(...);				{}
	#define MQTTMANAGER_TRACE(...);				{}
#endif


class MqttManager {

	public:

		static int init(ExtMem* extmem);

		/*
		 * return 0 - untouched
		 * return negative - error
		 * return positive - ok
		 */
		static int set_defaults(bool forced = 0);

		/*
		 * param getters
		 */
		static int get_hostname(mqtt_type_t type, char* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);
		static int get_port(mqtt_type_t type, uint32_t* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);
		static int get_username(mqtt_type_t type, char* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);
		static int get_password(mqtt_type_t type, char* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);

		static int get_connection(mqtt_type_t type, struct_mqtt* connection, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);

		/*
		 * param setters
		 */
		static int set_hostname(mqtt_type_t type, const char* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);
		static int set_port(mqtt_type_t type, const uint32_t val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);
		static int set_username(mqtt_type_t type, const char* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);
		static int set_password(mqtt_type_t type, const char* val, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);

		static int set_connection(mqtt_type_t type, struct_mqtt* connection, uint32_t ms = MQTTMANAGER_DEFAULT_TIMEOUT);

	private:

		static int				_fix_connection(mqtt_type_t type, bool forced);

		static	struct_mqtt*	_connection_ptr(mqtt_type_t type);
		static int				_save_connection(mqtt_type_t type);

		static	ExtMem*			_extmem;

		static	struct_mqtt		_connection_normal;
		static	struct_mqtt		_connection_backup;

		static bool 			_initialised;

		MQTTMANAGER_MUTEX_DEFINITION_H;

		MqttManager(){};
		~MqttManager(){};
  
};

#endif /* MQTTMANAGER_H */
