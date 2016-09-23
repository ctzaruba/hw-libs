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
 * - první 2 byty jsou stejné pro jednu skupinu chybových kódů (group id).
 * - druhé 2 byty se iterují podle konkrétní chyby.
 * - pokud nenastala chyba, funkce/třída/metoda vrací ERROR_CODE_OK = 0x00000000
 * - pokud nastala univerzální neidentifikovatelná chyba, vrací se ERROR_CODE_GENERAL_ERROR = 0xFFFFFFFF
 *
 *********************************************/

/*********************************************
 *        UNIVESAL ERROR CODES
 *        (group id 0x0000)
 *        (group id 0xFFFF)
 *********************************************/
#ifndef ERROR_CODE_OK
#define ERROR_CODE_OK							(uint32_t) 0x00000000
#endif

#ifndef ERROR_CODE_UNKNOWN_TOPIC
#define ERROR_CODE_UNKNOWN_TOPIC				(uint32_t) 0x00000001
#endif

#ifndef ERROR_CODE_MISSING_LABEL
#define ERROR_CODE_MISSING_LABEL				(uint32_t) 0x00000002
#endif

#ifndef ERROR_CODE_GENERAL_ERROR
#define ERROR_CODE_GENERAL_ERROR				(uint32_t) 0xFFFFFFFF
#endif

/*********************************************
 *        ERROR CODES FROM JSON VALIDATOR
 *        (group id 0x0001)
 *********************************************/
#ifndef ERROR_CODE_JSON_INVALID
#define ERROR_CODE_JSON_INVALID					(uint32_t) 0x00010000
#endif

#ifndef ERROR_CODE_JSON_MSGID_MISSING
#define ERROR_CODE_JSON_MSGID_MISSING			(uint32_t) 0x00010001
#endif

#ifndef ERROR_CODE_JSON_NOT_OBJECT
#define ERROR_CODE_JSON_NOT_OBJECT				(uint32_t) 0x00010002
#endif

/*********************************************
 *        ERROR CODES TOPIC INFO
 *        (group id 0x0002)
 *********************************************/

// unknown errors so far

/*********************************************
 *        ERROR CODES TOPIC COMMAND
 *        (group id 0x0003)
 *********************************************/

#ifndef ERROR_CODE_COMMAND_UNKNOWN_COMPONENT
#define ERROR_CODE_COMMAND_UNKNOWN_COMPONENT	(uint32_t) 0x00030000
#endif

#ifndef ERROR_CODE_COMMAND_UNKNOWN_FULLID
#define ERROR_CODE_COMMAND_UNKNOWN_FULLID		(uint32_t) 0x00030001
#endif

#ifndef ERROR_CODE_COMMAND_UNKNOWN_SHORTID
#define ERROR_CODE_COMMAND_UNKNOWN_SHORTID		(uint32_t) 0x00030002
#endif

#ifndef ERROR_CODE_COMMAND_CRC_ERROR
#define ERROR_CODE_COMMAND_CRC_ERROR			(uint32_t) 0x00030004
#endif

#ifndef ERROR_CODE_COMMAND_ADD_FAILED
#define ERROR_CODE_COMMAND_ADD_FAILED			(uint32_t) 0x00030005
#endif

#ifndef ERROR_CODE_COMMAND_REMOVE_FAILED
#define ERROR_CODE_COMMAND_REMOVE_FAILED		(uint32_t) 0x00030006
#endif

/*********************************************
 *        ERROR CODES TOPIC SETTINGS
 *        (group id 0x0004)
 *********************************************/

#ifndef ERROR_CODE_SETTINGS_HOSTNAME_ERROR
#define ERROR_CODE_SETTINGS_HOSTNAME_ERROR		(uint32_t) 0x00040000
#endif

/*********************************************
 *        ERROR CODES FROM SENDER
 *        (group id 0x0005)
 *********************************************/

/*
 * Zarizeni adresovane ve zprave nema status "saved" == true, zprava se se proto zahodila
 */
#ifndef ERROR_CODE_TX_MSG_NOT_SAVED
#define ERROR_CODE_TX_MSG_NOT_SAVED				(uint32_t) 0x00050000
#endif

/*
 * Adresovane zarizeni nema znamy interface (RS485/NRF), zprava se zahodi
 */
#ifndef ERROR_CODE_TX_MSG_UNKNOWN_ITF
#define ERROR_CODE_TX_MSG_UNKNOWN_ITF			(uint32_t) 0x00050001
#endif

/*
 * Takova zprava je chybna svym obsahem, tj. napr. topic name ma delku 0
 */
#ifndef ERROR_CODE_TX_MSG_INVALID
#define ERROR_CODE_TX_MSG_INVALID				(uint32_t) 0x00050002
#endif

/*
 * Zprava nemohla byt odeslana, protoze device neni enumerovan (nedokoncil se proces pripojeni k yodovi).
 */
#ifndef ERROR_CODE_TX_MSG_NOT_ENUMERATED
#define ERROR_CODE_TX_MSG_NOT_ENUMERATED		(uint32_t) 0x00050003
#endif

/*
 * Adresovane zarizeni vubec neni v device listu, zprava se zahodi.
 */
#ifndef ERROR_CODE_TX_MSG_DEV_NOT_IN_LIST
#define ERROR_CODE_TX_MSG_DEV_NOT_IN_LIST		(uint32_t) 0x00050004
#endif

/*
 * Chyba pri odesilani na nizsi vrstve (zarizeni se odpojilo, dusledek neresitelne kolize na sbernici, atp).
 */
#ifndef ERROR_CODE_TX_BASE_LVL
#define ERROR_CODE_TX_BASE_LVL					(uint32_t) 0x00050005
#endif

#endif /* _BYZANCE_ERROR_CODES_H */
