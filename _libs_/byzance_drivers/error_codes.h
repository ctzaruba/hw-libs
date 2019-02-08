#ifndef _BYZANCE_ERROR_CODES_H
#define _BYZANCE_ERROR_CODES_H

/*********************************************
 * README:
 *
 * Error kódy jsou určeny pro funkce, co budou jakkoliv komunikovat s Homerem.
 * Ostatní třídy a funkce si svoje rozhraní budou specifikovat lokálně.
 *
 * Error kódy mají následující pravidla pro vytváření:
 * - vždy je to 32 bitové číslo.
 * - makro má vždy prefix ERROR_CODE_
 * - je to cislo maximalne 8 cifer dlouhe
 * - horni ctyri cifry jsou stejné pro jednu skupinu chybových kódů (group id).
 * - spodni ctyri cifry se iterují podle konkrétní chyby.
 * - pokud nenastala chyba, funkce/třída/metoda vrací ERROR_CODE_OK = 0
 * - pokud nastala univerzální neidentifikovatelná chyba, vrací se ERROR_CODE_GENERAL_ERROR = 99999999
 *
 * SPORADIC ERROR
 * - Homer should repeat command again
 *
 * FATAL ERROR
 * - Homer must do something before he repeats command again
 *
 *********************************************/

/*********************************************
 *        UNIVESAL ERROR CODES
 *        (group id 0)
 *        (group id 9999)
 *********************************************/

/*	\def	ERROR_CODE_OK
 *	\brief	Everything is OK
 *
 *	It has no sporadic or fatal meaning
 *
 */
#ifndef ERROR_CODE_OK
#define ERROR_CODE_OK								(uint32_t) 0
#endif

/*	\def	ERROR_CODE_UNKNOWN_TOPIC
 *	\brief	Given MQTT topic is invalid
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_UNKNOWN_TOPIC
#define ERROR_CODE_UNKNOWN_TOPIC					(uint32_t) 1
#endif

/*	\def	ERROR_CODE_MISSING_LABEL
 *	\brief	Given JSON via MQTT doesn't contain some compulsory label
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_MISSING_LABEL
#define ERROR_CODE_MISSING_LABEL					(uint32_t) 2
#endif

/*	\def	ERROR_CODE_UNKNOWN_LABEL
 *	\brief	Given JSON should contain some enum value and given label is out of enum
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_UNKNOWN_LABEL
#define ERROR_CODE_UNKNOWN_LABEL					(uint32_t) 3
#endif

/*	\def	ERROR_CODE_MALLOC_ERROR
 *	\brief	Malloc failed (out of memory)
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_MALLOC_ERROR
#define ERROR_CODE_MALLOC_ERROR						(uint32_t) 4
#endif

/*	\def	ERROR_CODE_LOCK_ERROR
 *	\brief	Failed to lock mutex
 *
 *	Error type: sporadic
 *
 */
#ifndef ERROR_CODE_LOCK_ERROR
#define ERROR_CODE_LOCK_ERROR						(uint32_t) 5
#endif

/*	\def	ERROR_CODE_JSON_INVALID_TYPE
 *	\brief	JSON contains different data type than expected (e.g. integer instead of boolean etc.)
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_JSON_INVALID_TYPE
#define ERROR_CODE_JSON_INVALID_TYPE				(uint32_t) 6
#endif

/*	\def	ERROR_CODE_OUT_OF_RANGE
 *	\brief	Some settings is out of range
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_OUT_OF_RANGE
#define ERROR_CODE_OUT_OF_RANGE						(uint32_t) 7
#endif

/*	\def	ERROR_CODE_LED_ERROR
 *	\brief	LED module is not controlled by Byzance library
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_LED_ERROR
#define ERROR_CODE_LED_ERROR						(uint32_t) 8
#endif

/*	\def	ERROR_CODE_UNSUPPORTED
 *	\brief	Requested feature is not supported
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_UNSUPPORTED
#define ERROR_CODE_UNSUPPORTED						(uint32_t) 9
#endif

/*	\def	ERROR_CODE_GENERAL_ERROR
 *	\brief	Some general error
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_GENERAL_ERROR
#define ERROR_CODE_GENERAL_ERROR					(uint32_t) 99999999
#endif

/*********************************************
 *        ERROR CODES FROM JSON VALIDATOR
 *        (group id 1)
 *********************************************/
/*	\def	ERROR_CODE_JSON_INVALID
 *	\brief	Given JSON is not valid
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_JSON_INVALID
#define ERROR_CODE_JSON_INVALID						(uint32_t) 10000
#endif

/*	\def	ERROR_CODE_JSON_MID_MISSING
 *	\brief	MID (message id) is missing in JSON
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_JSON_MID_MISSING
#define ERROR_CODE_JSON_MID_MISSING					(uint32_t) 10001
#endif

/*	\def	ERROR_CODE_JSON_NOT_OBJECT
 *	\brief	JSON is not an object (as required)
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_JSON_NOT_OBJECT
#define ERROR_CODE_JSON_NOT_OBJECT					(uint32_t) 10002
#endif

/*********************************************
 *        ERROR CODES TOPIC INFO
 *        (group id 2)
 *********************************************/

// unknown errors so far

/*********************************************
 *        ERROR CODES TOPIC COMMAND
 *        (group id 3)
 *********************************************/
/*	\def	ERROR_CODE_COMMAND_UNKNOWN_COMPONENT
 *	\brief	Request to update binary in some component which doesn't exist
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_UNKNOWN_COMPONENT
#define ERROR_CODE_COMMAND_UNKNOWN_COMPONENT	   	(uint32_t) 30000
#endif

// NOTE: missing 30001 and 30002 (previously unknown fullid and unknown shortid)

/*	\def	ERROR_CODE_COMMAND_UNEXPECTED_PART
 *	\brief	Unexpected part during upload of binary
 *
 *	Error type:	fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_UNEXPECTED_PART
#define ERROR_CODE_COMMAND_UNEXPECTED_PART		   	(uint32_t) 30003
#endif

/*	\def	ERROR_CODE_COMMAND_CRC_ERROR
 *	\brief	CRC of currently uploading binary part or the whole binary is not valid
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_CRC_ERROR
#define ERROR_CODE_COMMAND_CRC_ERROR			   	(uint32_t) 30004
#endif

// NOTE: missing 30005, 30006 (previously add and remove failed); 30007 (backup failed) and 30008 (invalid device state)

/*	\def	ERROR_CODE_COMMAND_BIN_DUPLICITY
 *	\brief	Destination component during binary update already contains this binary
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_BIN_DUPLICITY
#define ERROR_CODE_COMMAND_BIN_DUPLICITY				(uint32_t) 30009
#endif

/*	\def	ERROR_CODE_ERASE_IN_PROGRESS
 *	\brief	Extmem erase (started in upload_start) already running
 *
 *	Error type: sporadic
 *
 */
#ifndef ERROR_CODE_COMMAND_ERASE_IN_PROGRESS
#define ERROR_CODE_COMMAND_ERASE_IN_PROGRESS			(uint32_t) 30010
#endif

// note: missing 30011 (previously autobackup enabled)

/*	\def	ERROR_CODE_BIN_MISSING
 *	\brief	Trying to update some component with binary which has no size
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_BIN_MISSING
#define ERROR_CODE_COMMAND_BIN_MISSING					(uint32_t) 30012
#endif

/*	\def	ERROR_CODE_BIN_INVALID
 *	\brief	Binary to update is not valid or exceeded size of some component
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_BIN_INVALID
#define ERROR_CODE_COMMAND_BIN_INVALID					(uint32_t) 30013
#endif

/*	\def	ERROR_CODE_BIN_DUPLICITY_BUFFER
 *	\brief	Buffer already contains requested binary
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_BIN_DUPLICITY_BUFFER
#define ERROR_CODE_COMMAND_BIN_DUPLICITY_BUFFER			(uint32_t) 30014
#endif

/*	\def	ERROR_CODE_COMMAND_UPLOAD_NOT_RUNNING
 *	\brief	Binary upload was already stopped
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_UPLOAD_NOT_RUNNING
#define ERROR_CODE_COMMAND_UPLOAD_NOT_RUNNING			(uint32_t) 30015
#endif

/*	\def	ERROR_CODE_FIRMWARE_DECLINED
 *	\brief	Autobackup is disabled and no valid backup is present
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_COMMAND_FIRMWARE_DECLINED
#define ERROR_CODE_COMMAND_FIRMWARE_DECLINED			(uint32_t) 30016
#endif

/*********************************************
 *        ERROR CODES TOPIC SETTINGS
 *        (group id 4)
 *********************************************/

/*	\def	ERROR_CODE_TIME_REFUSED
 *	\brief	Timesync is not enabled
 *
 *	Error type:	fatal
 *
 */
#ifndef ERROR_CODE_SETTINGS_TIME_REFUSED
#define ERROR_CODE_SETTINGS_TIME_REFUSED			(uint32_t) 40001
#endif

/*	\def	ERROR_CODE_BACKUP_MISSING
 *	\brief	Trying to disable autobackup but valid backup is missing
 *
 *	Error type: fatal
 *
 */
#ifndef ERROR_CODE_SETTINGS_BACKUP_MISSING
#define ERROR_CODE_SETTINGS_BACKUP_MISSING			(uint32_t) 4002
#endif

/*********************************************
 *        ERROR CODES FROM SENDER
 *        (group id 5)
 *********************************************/


/*********************************************
 *        ERROR CODES FOR EXTMEM
 *        (group id 6)
 *********************************************/
/*	\def	ERROR_CODE_EXTMEM_READ_ERROR
 *	\brief	Unexpected memory error
 *
 *	Error type:	sporadic
 *
 */
#ifndef ERROR_CODE_EXTMEM_READ_ERROR
#define ERROR_CODE_EXTMEM_READ_ERROR				(uint32_t) 60000
#endif

/*	\def	ERROR_CODE_EXTMEM_WRITE_ERROR
 *	\brief	Unexpected memory error
 *
 *	Error type: sporadic
 *
 */
#ifndef ERROR_CODE_EXTMEM_WRITE_ERROR
#define ERROR_CODE_EXTMEM_WRITE_ERROR				(uint32_t) 60001
#endif

/*	\def	ERROR_CODE_EXTMEM_ERASE_ERROR
 *	\brief	Unexpected memory error
 *
 *	Error type:	sporadic
 *
 */
#ifndef ERROR_CODE_EXTMEM_ERASE_ERROR
#define ERROR_CODE_EXTMEM_ERASE_ERROR				(uint32_t) 60002
#endif

/*********************************************
 *        ERROR CODES FOR INTMEM
 *        (group id 7)
 *********************************************/
/*	\def	ERROR_CODE_INTMEM_READ_ERROR
 *	\brief	Unexpected memory error
 *
 *	Error type:	sporadic
 *
 */
#ifndef ERROR_CODE_INTMEM_READ_ERROR
#define ERROR_CODE_INTMEM_READ_ERROR				(uint32_t) 70000
#endif

/*	\def	ERROR_CODE_INTMEM_WRITE_ERROR
 *	\brief	Unexpected memory error
 *
 *	Error type: sporadic
 *
 */
#ifndef ERROR_CODE_INTMEM_WRITE_ERROR
#define ERROR_CODE_INTMEM_WRITE_ERROR				(uint32_t) 70001
#endif

/*	\def	ERROR_CODE_INTMEM_ERASE_ERROR
 *	\brief	Unexpected memory error
 *
 *	Error type:	sporadic
 *
 */
#ifndef ERROR_CODE_INTMEM_ERASE_ERROR
#define ERROR_CODE_INTMEM_ERASE_ERROR				(uint32_t) 70002
#endif

#endif /* _BYZANCE_ERROR_CODES_H */
