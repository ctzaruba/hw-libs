#include "ByzanceLogger.h"

Serial		*ByzanceLogger::_serial;

#if BYZANCE_SUPPORTS_USB
USBSerial	*ByzanceLogger::_usb;
#endif

bool ByzanceLogger::_initialised;

LoggerSource_t ByzanceLogger::_log_source;

DebugLevel_t ByzanceLogger::_log_level = DEBUG_LEVEL_NONE;

// prefix default: enable
bool ByzanceLogger::_log_prefix = true;

char ByzanceLogger::_log_buffer[LOGGER_BUFFER_SIZE];

#if !BYZANCE_BOOTLOADER		//only for interrupt logger
MemoryPool<interrupt_log_t, INTERRUPTLOGGER_BUFF_LEN> *ByzanceLogger::_mpool = NULL;
Event<void(interrupt_log_t *p)> *ByzanceLogger::_event = NULL;
uint32_t ByzanceLogger::_alloc_error = 0;
#endif

LOGGER_MUTEX_DEFINITION_C;

void ByzanceLogger::init(Serial *serial){
	ByzanceLogger::_serial = serial;
	_log_source = LOGGER_SOURCE_SERIAL;
	_initialised = true;
}

#if BYZANCE_SUPPORTS_USB
void ByzanceLogger::init(USBSerial *serial){
	ByzanceLogger::_usb = serial;
	_log_source = LOGGER_SOURCE_USB;
	_initialised = true;
}
#endif

void ByzanceLogger::set_level(DebugLevel_t level){
	_log_level = level;
}

void ByzanceLogger::enable_prefix(bool prefix){
	_log_prefix = prefix;
}

void ByzanceLogger::log(const char* format, ...){

	LOGGER_INIT_CHECK;

	LOGGER_MUTEX_LOCK;

	/*
	 * serialize text
	 */
	va_list arg;
	va_start (arg, format);
	vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
	va_end (arg);

	switch(_log_source){
		case LOGGER_SOURCE_SERIAL:
			ByzanceLogger::_serial->printf(_log_buffer);

			// wait until written
			while(!_serial->writeable());

			break;
	#if BYZANCE_SUPPORTS_USB
		case LOGGER_SOURCE_USB:

			ByzanceLogger::_usb->printf(_log_buffer);

			// wait until written
			while(!_usb->writeable());

			break;
	#endif
	}

	LOGGER_MUTEX_UNLOCK;
}

void ByzanceLogger::new_log(DebugLevel_t lvl, const char* comp, const char* func, int line, const char* format, ...){

	LOGGER_INIT_CHECK;

	// log level is lower than requested
	if(_log_level<lvl){
		return;
	}

#if !BYZANCE_BOOTLOADER		//only for interrupt logger
	if(core_util_is_isr_active()){	//ISR context
		if(_event == NULL || _mpool == NULL){
			return;	//not initiased yet
		}

		interrupt_log_t *buffer = _mpool->calloc();
		if(buffer == NULL){
			_alloc_error++;
			return;
		}
		va_list arg;
		va_start (arg, format);
		vsnprintf(buffer->arg, 256, format, arg);
		va_end (arg);

		strncpy(buffer->comp,comp,16);
		buffer->comp[15] = 0;

		strncpy(buffer->func,func,32);
		buffer->func[31] = 0;

		buffer->line = line;

		if(_event->post(buffer) == 0){
			_mpool->free(buffer);
			_alloc_error++;
		}

		return;
	}
#endif

	LOGGER_MUTEX_LOCK;

	// todo: log prefix

	/*
	 * solve component name, function, line
	 */
	switch(_log_source){
	case LOGGER_SOURCE_SERIAL:
		ByzanceLogger::_serial->printf("%s: %s, %d: ", comp, func, line);
		// wait until written
		while(!_serial->writeable());
		break;

	#if BYZANCE_SUPPORTS_USB
	case LOGGER_SOURCE_USB:
		ByzanceLogger::_usb->printf("%s: %s, %d: ", comp, func, line);
		// wait until written
		while(!_usb->writeable());
		break;
	#endif
	}

	/*
	 * serialize text
	 */
	va_list arg;
	va_start (arg, format);
	vsnprintf(_log_buffer, LOGGER_BUFFER_SIZE, format, arg);
	va_end (arg);

	switch(_log_source){
		case LOGGER_SOURCE_SERIAL:
			ByzanceLogger::_serial->printf(_log_buffer);

			// wait until written
			while(!_serial->writeable());

			break;
	#if BYZANCE_SUPPORTS_USB
		case LOGGER_SOURCE_USB:

			ByzanceLogger::_usb->printf(_log_buffer);

			// wait until written
			while(!_usb->writeable());

			break;
	#endif
	}

	LOGGER_MUTEX_UNLOCK;
}

void ByzanceLogger::prefix_str(DebugLevel_t lvl, char* prefix){
	if(_log_prefix){
		switch(lvl){
		case DEBUG_LEVEL_LOG:
			strcpy(prefix, "[LOG]");
			break;
		case DEBUG_LEVEL_ERROR:
			strcpy(prefix, "[ERR]");
			break;
		case DEBUG_LEVEL_WARNING:
			strcpy(prefix, "[WRN]");
			break;
		case DEBUG_LEVEL_INFO:
			strcpy(prefix, "[INF]");
			break;
		case DEBUG_LEVEL_DEBUG:
			strcpy(prefix, "[DBG]");
			break;
		case DEBUG_LEVEL_TRACE:
			strcpy(prefix, "[TRC]");
			break;
		default:
			strcpy(prefix, "[???]");
		}
	}

	strcpy(prefix, "");
}

#if !BYZANCE_BOOTLOADER		//only for interrupt logger
void ByzanceLogger::init_ISR_logger(EventQueue *queue){
	if(_event == NULL){
		_event = new Event<void(interrupt_log_t *p)>(queue,_isr_print);
	}
	if(_mpool == NULL){
		_mpool = new MemoryPool<interrupt_log_t, INTERRUPTLOGGER_BUFF_LEN>;
	}
}


void ByzanceLogger::_isr_print(interrupt_log_t *p){
	if(p == 0)
		return;
	ByzanceLogger::log("%s ISR: %s, %d: %s", p->comp, p->func, p->line, p->arg);
	_mpool->free(p);
}

uint32_t ByzanceLogger::get_alloc_error(){
	return _alloc_error;
}
#endif

