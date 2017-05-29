#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)

#ifndef YODA_BACKUP_FIRMWARE_H
#define YODA_BACKUP_FIRMWARE_H

#include "mbed.h"

#include "error_codes.h"
#include "IntMem.h"
#include "ExtMem.h"
#include "intmem_config.h"
#include "extmem_config.h"
#include "struct_binary.h"
#include "show_binary.h"
#include "StructRoutines.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

#ifndef BACKUP_DEBUGGING_LEVEL
#define BACKUP_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if BACKUP_DEBUGGING
	#if BACKUP_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define BACKUP_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define BACKUP_LOG(...);		{}
	#endif

	#if BACKUP_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define BACKUP_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define BACKUP_ERROR(...);		{}
	#endif

	#if BACKUP_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define BACKUP_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define BACKUP_WARNING(...);	{}
	#endif

	#if BACKUP_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define BACKUP_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define BACKUP_INFO(...);	{}
	#endif

	#if BACKUP_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define BACKUP_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define BACKUP_DEBUG(...);		{}
	#endif

	#if BACKUP_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define BACKUP_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define BACKUP_TRACE(...);		{}
	#endif

#else
	#define BACKUP_LOG(...);		{}
	#define BACKUP_ERROR(...);		{}
	#define BACKUP_WARNING(...);	{}
	#define BACKUP_INFO(...);		{}
	#define BACKUP_DEBUG(...);		{}
	#define BACKUP_TRACE(...);		{}
#endif

/** TODO: dopsat
 *
 * @param  extmem
 * @param  intmem
 * @return <0	error code
 * @return 0	firmware is backed up, no backup needed
 * @return >0	number of iterations for process function
 */
int backup_firmware_prepare(ExtMem *extmem);

/** TODO: dopsat
 *
 * @param  extmem
 * @param  intmem
 * @return <0	error code
 * @return 0	OK
 */
int backup_firmware_process(ExtMem *extmem, IntMem *intmem, int cnt);

/** TODO: dopsat
 *
 * @param  extmem
 * @param  intmem
 * @return 0	OK
 * @return <0	error code
 */
int backup_firmware_finish(ExtMem *extmem);

#endif /* YODA_BACKUP_FIRMWARE_H */

#endif /* TARGETS DEFINED */
