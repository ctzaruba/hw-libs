#ifndef FLASH_H
#define FLASH_H

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "mbed.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"
#include "ExtMem.h"

#ifndef FLASH_DEBUGGING_LEVEL
#define FLASH_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if FLASH_DEBUGGING
	#if FLASH_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define FLASH_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define FLASH_LOG(...);		{}
	#endif

	#if FLASH_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define FLASH_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define FLASH_ERROR(...);		{}
	#endif

	#if FLASH_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define FLASH_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define FLASH_WARNING(...);	{}
	#endif

	#if FLASH_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define FLASH_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define FLASH_INFO(...);	{}
	#endif

	#if FLASH_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define FLASH_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define FLASH_DEBUG(...);		{}
	#endif

	#if FLASH_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define FLASH_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define FLASH_TRACE(...);		{}
	#endif

#else
	#define FLASH_LOG(...);		{}
	#define FLASH_ERROR(...);		{}
	#define FLASH_WARNING(...);	{}
	#define FLASH_INFO(...);		{}
	#define FLASH_DEBUG(...);		{}
	#define FLASH_TRACE(...);		{}
#endif

class Flash {

	// list of classes that can access protected functions
	friend class Byzance;

	public:

		/** Read data from external flash memory
		 *
		 * @param offset	offset from begin
		 * @param data		data to be read
		 * @param size		size of data in bytes
		 * @return positive	number of read bytes
		 * @return negative	error code
		 */
		static int read(uint32_t offset, void *data, uint32_t size);

		/** Write data to external flash memory
		 *
		 * @param	offset	offset from begin
		 * @param	data	data to be written
		 * @param	size	size of data in bytes
		 * @return	positive	number of written bytes
		 * @return	negative	error code
		 */
		static int write(uint32_t offset, void *data, uint32_t size);

		/** Size of user part in external flash memory
		 *
		 * @param	none
		 * @return	size of user part in bytes
		 */
		static int size(void);

		/** Ready
		 *
		 * @param	none
		 * @return	true/false
		 */
		static bool ready(void);

	protected:

		// can be called only from friend class -> Byzance class
		static void init(ExtMem* extmem);

		/** Prevent user to write outside of the user area
		 *
		 * @param	addr	address
		 * @return	true/false
		 */
		static bool addr_ok(uint32_t offset);

	private:

		static ExtMem*	_extmem;
		static bool		_initialised;

		/*
		 * Private constructor and destructor
		 */
		Flash() {};
		~Flash() {};
};
#endif /* TARGETS DEFINED */


#endif /* CONSOLE_H */
