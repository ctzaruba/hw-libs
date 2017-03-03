/*
 * ProtocolPlus.h
 *
 *  Created on: 6. 9. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUS_H_
#define BYZANCE_PROTOCOLPLUS_H_

#include "DevList.h"
#include "ByzanceCore.h"
#include "ProtocolDefinitions.h"
#include "ProtocolBase.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "error_codes.h"
#include "LedModule.h"
#include "byzance_debug.h"
#include "Watchdog.h"
#include "struct_binary.h"
#include "StructRoutines.h"

#define	ID_REPEAT_PERIOD					((int32_t)2400)		// Casova zakladna pro opakovani vymeny Short-Full.
#define	ID_REPEAT_ATTEMPT					((uint8_t)12)		// Kolikrat se Device pokusi o enuemraci, pak se Device prestane aktivne snazit.


#define	ID_EXCHANGE_STEP_1					((uint8_t)0)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).
#define	ID_EXCHANGE_STEP_2					((uint8_t)1)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).
#define	ID_EXCHANGE_STEP_3					((uint8_t)2)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).
#define	ID_EXCHANGE_STEP_4					((uint8_t)3)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).

#define	PLUS_BASE_ATTEMPT_USER				((uint32_t)32)		// Odesilani user dat - kolikrat se Plus vrstva pokusi odeslat transakci pres Base vrstuv nez vyhlasi error (= prevzeti dat Base vrstvou).
#define	PLUS_BASE_ATTEMPT_BIN				((uint32_t)32)		// Odesilani binarky - kolikrat se Plus vrstva pokusi odeslat transakci pres Base vrstuv nez vyhlasi error (= prevzeti dat Base vrstvou).

#define PLUS_SEND_FAILED_USER				((uint32_t)7)		// Kolikrat se zopakuje pokus o odeslani user dat Base vrstvou

#define PLUS_SEND_BIN_WAIT					((uint32_t)30)		// Doba, po kterou Plus vrstva ceka nez vysle dalsi balik binarky - ucel: aby i ostatni Device meli po cas prenosu binarky sanci neco poslat.

//#define PROT_PLUS_PCKT_HEAD_LEN				((uint8_t)4)		// Plus vrstva ma sva provozni data, pridava taky nejaky overhead.
#define PROT_PLUS_PCKT_DATA_LEN				(BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef))	// Max. delka dat, co je schopna odejit pres Plus vrstvu.

#define PROT_PLUS_BIN_BLOCK_LEN 			((uint32_t) 452)	// Datova velikost balicku binarky odesilane v ramci jedne transakce. Nesmi prekrocit PROT_PLUS_PCKT_DATA_LEN (
#define PROT_PLUS_BIN_SUB_HEAD_LEN 			((uint32_t) 10)		// Subhlavicka binarky ma 8B, ale dalsi 2 jsou, aby cislo 450 bylo delitelne 4 beze zbytku.
#define PROT_PLUS_BIN_REPEAT				((uint32_t) 4)		// Kolirkat se Plus vrstva pokusu zopakovat cely proces vyslani transakce.


#define RADIO_NRF_ADDRESS_SERVICE			((uint32_t)0xCC01DD23)					// Vychozi adresa pro vysilani na bezdratu.
#define RADIO_NRF_BEACCON_CNTR				((uint32_t)3)							// Kolikrat za sebou chci poslat beacon s novou adresou.




#ifndef PROT_PLUS_DEBUGGING
#define PROT_PLUS_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_DEBUGGING
	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_LOG(...);			{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_ERROR(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_WARNING(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_INFO(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_DEBUG(...);		{}
	#endif

	#if PROT_PLUS_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_TRACE(...);		{}
	#endif

#else
	#define PROT_PLUS_LOG(...);				{}
	#define PROT_PLUS_ERROR(...);			{}
	#define PROT_PLUS_WARNING(...);			{}
	#define PROT_PLUS_INFO(...);			{}
	#define PROT_PLUS_DEBUG(...);			{}
	#define PROT_PLUS_TRACE(...);			{}
#endif




#ifndef PROT_PLUS_ENUM_DEBUGGING
#define PROT_PLUS_ENUM_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_ENUM_DEBUGGING
	#if PROT_PLUS_ENUM_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_ENUM_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_ENUM_LOG(...);		{}
	#endif

	#if PROT_PLUS_ENUM_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_ENUM_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_ENUM_ERROR(...);		{}
	#endif

	#if PROT_PLUS_ENUM_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_ENUM_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_ENUM_WARNING(...);	{}
	#endif

	#if PROT_PLUS_ENUM_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_ENUM_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_ENUM_INFO(...);		{}
	#endif

	#if PROT_PLUS_ENUM_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_ENUM_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_ENUM_DEBUG(...);		{}
	#endif

	#if PROT_PLUS_ENUM_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_ENUM_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_ENUM_TRACE(...);		{}
	#endif

#else
	#define PROT_PLUS_ENUM_LOG(...);			{}
	#define PROT_PLUS_ENUM_ERROR(...);			{}
	#define PROT_PLUS_ENUM_WARNING(...);		{}
	#define PROT_PLUS_ENUM_INFO(...);			{}
	#define PROT_PLUS_ENUM_DEBUG(...);			{}
	#define PROT_PLUS_ENUM_TRACE(...);			{}
#endif




#ifndef PROT_PLUS_BEACON_DEBUGGING
#define PROT_PLUS_BEACON_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_BEACON_DEBUGGING
	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_BEACON_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_LOG(...);		{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_BEACON_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_ERROR(...);	{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_BEACON_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_WARNING(...);	{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_BEACON_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_INFO(...);		{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_BEACON_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_BEACON_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_BEACON_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_BEACON_LOG(...);			{}
	#define PROT_PLUS_BEACON_ERROR(...);		{}
	#define PROT_PLUS_BEACON_WARNING(...);		{}
	#define PROT_PLUS_BEACON_INFO(...);			{}
	#define PROT_PLUS_BEACON_DEBUG(...);		{}
	#define PROT_PLUS_BEACON_TRACE(...);		{}
#endif



#ifndef PROT_PLUS_PING_DEBUGGING
#define PROT_PLUS_PING_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_PING_DEBUGGING
	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_PING_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_LOG(...);		{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_PING_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_ERROR(...);	{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_PING_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_WARNING(...);	{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_PING_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_INFO(...);		{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_PING_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_PING_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_PING_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_PING_LOG(...);			{}
	#define PROT_PLUS_PING_ERROR(...);		{}
	#define PROT_PLUS_PING_WARNING(...);		{}
	#define PROT_PLUS_PING_INFO(...);			{}
	#define PROT_PLUS_PING_DEBUG(...);		{}
	#define PROT_PLUS_PING_TRACE(...);		{}
#endif



#ifndef PROT_PLUS_STATE_DEBUGGING
#define PROT_PLUS_STATE_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_STATE_DEBUGGING
	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_STATE_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_LOG(...);		{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_STATE_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_ERROR(...);	{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_STATE_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_WARNING(...);	{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_STATE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_INFO(...);		{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_STATE_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_STATE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_STATE_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_STATE_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_STATE_LOG(...);			{}
	#define PROT_PLUS_STATE_ERROR(...);		{}
	#define PROT_PLUS_STATE_WARNING(...);		{}
	#define PROT_PLUS_STATE_INFO(...);			{}
	#define PROT_PLUS_STATE_DEBUG(...);		{}
	#define PROT_PLUS_STATE_TRACE(...);		{}
#endif



#ifndef PROT_PLUS_BIN_DEBUGGING
#define PROT_PLUS_BIN_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_BIN_DEBUGGING
	#if PROT_PLUS_BIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_BIN_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_BIN_LOG(...);		{}
	#endif

	#if PROT_PLUS_BIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_BIN_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_BIN_ERROR(...);	{}
	#endif

	#if PROT_PLUS_BIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_BIN_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_BIN_WARNING(...);	{}
	#endif

	#if PROT_PLUS_BIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_BIN_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_BIN_INFO(...);		{}
	#endif

	#if PROT_PLUS_BIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_BIN_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_BIN_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_BIN_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_BIN_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_BIN_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_BIN_LOG(...);			{}
	#define PROT_PLUS_BIN_ERROR(...);		{}
	#define PROT_PLUS_BIN_WARNING(...);		{}
	#define PROT_PLUS_BIN_INFO(...);		{}
	#define PROT_PLUS_BIN_DEBUG(...);		{}
	#define PROT_PLUS_BIN_TRACE(...);		{}
#endif




// Nevyjssi obecne stavy teto vrstvy.
enum PLUS_STATE : uint8_t{
	PLUS_STATE_READY = 0, 		// Volno, nevysila ani neprijima.
	PLUS_STATE_BUSY_TX,			// Obsazeno vysilanim.
	PLUS_STATE_BUSY_RX			// Obsazeno prijmem.
};

// Typy prenasecnyhc transakci
enum PLUS_DATA_TYPE : uint8_t{
	PLUS_TYPE_USER = 0, 		// Bezna data - komunikace Homer - Yoda -Device a zpet.
	PLUS_TYPE_ENUM = 1,			// Data procesu enumerace.
	PLUS_TYPE_BIN = 2,			// Data pro odesilani binarky.
	PLUS_TYPE_BEACON = 3,		// Data beacon manageru.
	PLUS_TYPE_PING = 4			// Data ping manageru.
};





typedef union PlusHeadStruct{
    struct plus_head{
    	uint32_t bCRC:             		8;				// CRC soucet -  musi byt prvni, aby byl prvni v all poli
		uint32_t bType:           		4;				// Typ dat v prenosu.
		uint32_t bLen:			  		20;				// Delka dat
	} item;
    uint8_t  							all[sizeof(plus_head)];
} PlusHeadStructTypeDef;





// #########################################################################
// ###
// ### PRENOS USER
// ###
// #########################################################################
// Hlavni union pro user data
typedef union UserTransactionStruct{
	struct{
		PlusHeadStructTypeDef			head;	// Musi byt prvni kvuli CRC na 1. bytu
		uint8_t 						data[BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef)];
	} item;
    uint8_t  							all[BASE_TRANSACTION_MAX_DATA_LEN];
} UserTransactionStructTypeDef;



// #########################################################################
// ###
// ### PRENOS BINARKY
// ###
// #########################################################################
// Obecne stavy prenosu binarky.
enum BIN_STATE : uint8_t{
	BIN_STATE_NONE = 0,
	BIN_STATE_START,
	BIN_STATE_ERASE,
	BIN_STATE_FLASH_CLEANED,
	BIN_STATE_PROGRESS,
	BIN_STATE_LAST,
	BIN_STATE_FINISHED
};


// Datova transakce pro reseni enumerace.
typedef union BinTransactionStruct{
	struct{
		PlusHeadStructTypeDef			head;	// Musi byt prvni kvuli CRC na 1. bytu

		uint32_t type:					4;		// enum BIN_TYPE : uint8_t
		uint32_t phase:					4;		// enum BIN_PHASE : uint8_t
		uint32_t cntr:					24;
		uint32_t 						len;
		uint8_t 						data[PROT_PLUS_BIN_BLOCK_LEN];
	} item;
    uint8_t  							all[PROT_PLUS_BIN_BLOCK_LEN + PROT_PLUS_BIN_SUB_HEAD_LEN + sizeof(PlusHeadStructTypeDef)];	// Velikost data + bin hlavicka + plus hlavicka, celkem 460
} BinTransactionStructTypeDef;


// Struktura pouzivan apro rizeni prenosu binarky
typedef struct BinServiceProcess{
    BIN_STATE						state;
    bool 							state_procenta;
    int32_t							timeout;
    int16_t							block_cntr;

#if defined(TARGET_BYZANCE_YODAG2)
    struct Yoda{
        int16_t						send_short_id;
        uint32_t					len;
        BIN_TYPE					type;
        int16_t						block_size;
        bool						wait_for_base;
        uint16_t					block_err_cntr;		// Pocitadlo TxFailed volani od Base vrstvy (pocet failu pri prenosu balicku).
        int32_t						erase_time;
    }y;
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
    struct Device{
		//uint16_t					page_rewrite;
		uint8_t						page_erased;
		uint32_t					offset;
		//uint8_t						buffer[ADDR_FLASH_DEVICE_PAGE_SIZE + BASE_TRANSACTION_MAX_DATA_LEN + 20];	// velikost page ve FLASH + jedna transakce (= nehorsi pripad), neco navic pro jistotu.
		//uint8_t 					buffer_temp[BASE_TRANSACTION_MAX_DATA_LEN + 20];	// Co zbyde po prepsani page do FLASH.
    }d;
#endif
} BinControlTypeDef;




// #########################################################################
// ###
// ### ENUMERACE
// ###
// #########################################################################
// Polzky do promenne type v EnumerationStructTypeDef.
enum ENUM_PCKT_TYPE : uint8_t{
	ENUM_PCKT_TYPE_EN = 0, 					// Stav pro beznou enuemraci po startu zarizeni.
	ENUM_PCKT_TYPE_DIS,						// Prubeh ENUM_PCKT_TYPE_EN ma byt zakoncem zakazanim device.
	ENUM_PCKT_TYPE_BROADCAST_BRUTE,			// Vynutim si opakovani enumerace vsech device najednou - enumerovane, neenumerovane, proste vsechny.
	ENUM_PCKT_TYPE_BROADCAST_SOFT,			// Vynutim si opakovani enumerace vsech device najednou - pouze ty NEenumerovane.
	ENUM_PCKT_TYPE_BROADCAST_DEF,			// Enumerace konkretniho zarizeni, pro ktere neznam short id..
	ENUM_PCKT_TYPE_UNICAST,					// Enumarce zarizeni se znamym short id
	ENUM_PCKT_TYPE_DEAD						// Pouziva se vubec aktivne?
};

// Obecne stavy enumerace.
enum ENUM_STATE : uint8_t{
	ENUM_STATE_FINISHED = 0,
	ENUM_STATE_PROGRESS,
	ENUM_STATE_FAILED,
	ENUM_STATE_STARTUP,
	ENUM_STATE_NONE,
	ENUM_STATE_DISABLED
};


// Hlavni union pro reseni enumerace.
typedef union EnumTransactionStruct{
	struct{
		PlusHeadStructTypeDef			head;		// Musi byt prvni kvuli CRC na 1. bytu

		uint8_t type:					4;			// Typ enumerace (do budoucna pro re-enumeraci atp).
		uint8_t step:					4;			// Krok enumeracniho procesu.
		int16_t 						short_id;
		uint8_t 						full_id[FULL_ID_LENGTH + 1];	// Znak navi pro terminacni nulu.
		uint32_t						yoda_hash;
	} item;
    uint8_t  							all[40 + sizeof(PlusHeadStructTypeDef)];	// Velikost tak, aby to vyslo na dva packety (4 Byte tento union + data)..
} EnumTransactionStructTypeDef;


// Struktura pouzivane pro rizeni enuemrace
typedef struct EnumControlStruct{
    ENUM_STATE						state;
    //WorkEnumStructTypeDef			data;			// Lokalni pamet pro rizeni enumerace.
    uint8_t 						full_id[25];
    int16_t							short_id;
    uint8_t							repeat;			// - fixme dev????
    int32_t							step_time;		// Cas posledniho stepu - fixme dev + yoda??
    int32_t							repeat_time;	// Cas posledniho opakovani - fixme dev????
    uint32_t						repeat_time_rand;
    int32_t							radio_back_time;
    bool							radio_back_bool;
} EnumControlStructTypeDef;


// #########################################################################
// ###
// ### SERVICE
// ###
// #########################################################################

// Datova transakce pro prenaseni beaconu.
typedef union ServiceTransactionStruct{
	struct{
		PlusHeadStructTypeDef		head;

		uint32_t					address;		// Adresa, na ktere s bude nove komunikovat.
		uint8_t 					index;			// Informace o tom, po kolikate tuto informaci posilam.
	} item;
    uint8_t  						all[8 + sizeof(PlusHeadStructTypeDef)];			// Ma to 8B cele, rika GCC.
} ServiceTransactionStructTypeDef;




// #########################################################################
// ###
// ### OBECNE VECI PLUS VRSTVY
// ###
// #########################################################################
typedef union CommonTransactionStruct{
    struct {
    	uint32_t bCRC:             		8;				// CRC soucet -  musi byt prvni, aby byl prvni v all poli
		uint32_t bType:           		4;				// Typ dat v prenosu.
		uint32_t bLen:			  		20;				// Delka dat
		uint8_t 						data[BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef)]; 	// Minus hlavicka (promenne vyse).
	} item;
    uint8_t  							all[BASE_TRANSACTION_MAX_DATA_LEN];
} CommonTransactionStructTypeDef;




// Hlavni union v ramci teto vrstvy - ten se prenasi po sbernici - kopiruji se do neho vsechny ostatni TransactionStructTypeDef struktury.
typedef struct AllTransactionConfigStruct{
	int16_t								short_id;
	//CommonTransactionStructTypeDef*		p_transaction;	// Nunto inicializovat v constructoru
	uint8_t * 							data;
	//PlusHeadStructTypeDef				head;
	uint16_t							data_len;
	bool								multiple;
	bool								need_ack;
	PLUS_DATA_TYPE						type;
	bool								busy;			// Nunto inicializovat v constructoru
	int16_t								tid;
	int32_t								timeout;
} AllTransactionConfigStructTypeDef;





typedef struct AllControlStruct{
    PLUS_STATE							state;						// Stav plus vrstvy.
    Timer								timer;						// Spolecny timer pro Plus vrstvu.
    uint8_t								user_tx_failed_cntr;		// Kolikrat se ma Plus vrstva pokusit odeslat user data (MQTT msg) pri selhani
    uint16_t							base_to_plus_cntr;			// Pocet pokusu o predani dat z Plus vrtvy do Base, po vycerpani nastane failed (inkrementace repeat_cntr)

   // bool								base_to_plus_flag;			// Flag indikujici, ze se maji data predat z plus do base vrstvy
    CommonTransactionStructTypeDef		transaction_common;
    UserTransactionStructTypeDef		transaction_user;			// Fyzicka datova struktura posilana po sbernicich - urcena pro user data
    EnumTransactionStructTypeDef		transaction_enum;
    BinTransactionStructTypeDef			transaction_bin;
    ServiceTransactionStructTypeDef		transaction_beacon;
    ServiceTransactionStructTypeDef		transaction_ping;


	AllTransactionConfigStructTypeDef	config_queue[5];
	AllTransactionConfigStructTypeDef	* config_pointer;
}AllControlStructTypeDef;





template <class W> class ProtocolPlus{
protected:
	W 														*_bus = NULL;
    Watchdog                                				* _wd;
	ItfEnum_TypeDef											_my_itf;

	AllControlStructTypeDef									plus_all;
	BinControlTypeDef										plus_bin;
	EnumControlStructTypeDef								plus_enum;


    Callback<void(uint8_t *, uint16_t, int16_t)> 			_sender_callback_rx_finished;	// Callback pro MSG zpravy ze Senderu.
    Callback<void(uint8_t *, uint16_t, int16_t)>			_sender_callback_tx_finished;	// Callback pro MSG zpravy ze Senderu.
    Callback<void(uint8_t)> 								_sender_callback_overflow;		// Callback na preteceni bufferu v nizsich vrve.
    Callback<void(uint8_t *, uint16_t, int16_t)> 			_sender_callback_tx_failed;		// Callback pro MSG zpravy ze Senderu.

#if defined(TARGET_BYZANCE_YODAG2)
    ExtMem 													* _ext_mem = NULL;

	Callback<void(char*)> 									_sender_callback_new_device_found;
	Callback<void(uint32_t, int16_t, BIN_TYPE)> 			_sender_callback_bin_failed;			// Prenos binarky selhal.
	Callback<void(void)> 									_sender_callback_beacon_tx_finished;	// Callback po tom, co se dokoncilo poslani beaconu.
	Callback<void(void)> 									_sender_callback_beacon_tx_failed;
	Callback<void(void)> 									_sender_callback_enum_tx_failed;
	Callback<void(void)> 									_sender_callback_ping_tx_finished;	// Callback po tom, co se dokoncilo poslani pingu.
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	IntMem 													* _int_mem = NULL;
	Callback<void(int16_t)> 								_sender_callback_connection_change;
	Callback<void(uint8_t)> 								_sender_callback_bin_transfered;		// Prenos binarky byl uspesny dokoncen.
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_beacon_rx_finished;	// Callback po tom, co se dokoncilo prijem beaconu.
#endif

#if defined(TARGET_BYZANCE_BUSKITG2)
	IntMem 													* _int_mem = NULL;
	Callback<void(int16_t)> 								_sender_callback_connection_change;
	Callback<void(uint8_t)> 								_sender_callback_bin_transfered;		// Prenos binarky byl uspesny dokoncen.
	Callback<void(uint32_t, uint8_t)> 						_sender_callback_ping_rx_finished;		// Callback po tom, co se dokoncilo prijem pingu.
#endif






public:
	// Konstruktor
	ProtocolPlus(W *bus, ItfEnum_TypeDef my_itf){
		_bus = bus;
		_my_itf = my_itf;

		plus_all.timer.start();
		plus_all.state = PLUS_STATE_READY;

		plus_all.config_pointer = NULL;
		//plus_all.base_to_plus_flag = false;

		plus_all.config_queue[0].busy = false;
		plus_all.config_queue[1].busy = false;
		plus_all.config_queue[2].busy = false;
		plus_all.config_queue[3].busy = false;
		plus_all.config_queue[4].busy = false;

		plus_all.config_queue[0].data = NULL;
		plus_all.config_queue[1].data = NULL;
		plus_all.config_queue[2].data = NULL;
		plus_all.config_queue[3].data = NULL;
		plus_all.config_queue[4].data = NULL;




		// Init hodnot pro enumeraci (zbytek enumerace v enum_state machine).
		plus_enum.state = ENUM_STATE_STARTUP;

		// Init hodnot pro prenos binarky.
		plus_bin.state = BIN_STATE_NONE;
		plus_bin.block_cntr = 0;

		// Pripojim zde definovane posluchace (plus_core_callback_xxx) na udalosti z BASE vrstvy.
		_bus->attach_base_callback_tx_finished(this, &ProtocolPlus::plus_core_callback_tx_finished);
		_bus->attach_base_callback_rx_finished(this, &ProtocolPlus::plus_core_callback_rx_finished);
		_bus->attach_base_callback_overflow(this, &ProtocolPlus::plus_core_callback_overflow);
		_bus->attach_base_callback_tx_failed(this, &ProtocolPlus::plus_core_callback_tx_failed);
	};



	/**
	 * Funkce pro odesilani dat ze Senderu. Typicky jde o Msg (MQTT zpravu) jdouci na Device/Yodu.
	 * Tato funkce by mela byt viditelna z vnejsku.
	 */
	int16_t send_user(uint8_t * data, uint32_t data_len, int16_t usShortID){
		PROT_PLUS_TRACE("[PLUS][%s] send_user\n", print_itf());

		// fixme  - tot by se melo presunout do zpracovani v plus_scheduler_run
		/*if(plus_all.state != PLUS_STATE_READY){
			return -100;
		}
		plus_all.state = PLUS_STATE_BUSY_TX;
		PROT_PLUS_TRACE("[PLUS][%s] >>> BUSY TX 2\n", print_itf());*/

		// Beru pouze validni delku dat.
		if(data_len > PROT_PLUS_PCKT_DATA_LEN){
			PROT_PLUS_ERROR("[PLUS][%s] send_data: max data length exceed (%d, max=%d)\n", print_itf(), data_len, PROT_PLUS_PCKT_DATA_LEN);
			return -101;
		}

		//Pokud data struktura obsazena, zadna data neprevezmu.
		if(plus_queue_busy(PLUS_TYPE_USER)){
			return -102;
		}

		// Nakopiruju si CISTA odesilana data k sobe.
		memcpy(plus_all.transaction_user.item.data, data, data_len);

		// Vyplnim HLAVICKU PLUS vrstvy.
		plus_all.transaction_user.item.head.item.bType = PLUS_TYPE_USER;
		plus_all.transaction_user.item.head.item.bLen = data_len + sizeof(PlusHeadStructTypeDef);
		plus_all.transaction_user.item.head.item.bCRC = 0;	// todo doplnit crc

		plus_all.user_tx_failed_cntr = 0;

		// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
		return plus_scheduler_add(plus_all.transaction_user.all, data_len + sizeof(PlusHeadStructTypeDef), PLUS_TYPE_USER, usShortID, true, true);
	}


	/**
	 * Odesle binarku o dane delce a danem typu na urcene Short ID.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type){
		PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] send_bin\n", print_itf());

		plus_bin.block_cntr = 0;		// Hned na zacatku. Predchozi prenos binarky a tedka obsazena sbernice by vyustilo
		plus_bin.y.block_err_cntr = 0; // ve status_update = 100%.
		plus_bin.state_procenta = false;


		if((plus_all.state != PLUS_STATE_READY) || (plus_bin.state != BIN_STATE_NONE)){
			PROT_PLUS_BIN_ERROR("[PLUS][%s] Return - obsazeno\n", print_itf());
			PROT_PLUS_BIN_DEBUG("[PLUS][%s] plus_state=%d, bin_state=%d\n", print_itf(), plus_all.state, plus_bin.state);
			return 1;
		}
		plus_bin.state = BIN_STATE_START;
		plus_all.state = PLUS_STATE_BUSY_TX;
		PROT_PLUS_TRACE("[PLUS][%s] >>> BUSY TX 1 ***\n", print_itf());

		plus_bin.y.len = binary_len;
		plus_bin.y.send_short_id = short_id;
		plus_bin.y.type = binary_type;
		plus_bin.timeout = plus_all.timer.read_ms();
		return 0;
	}
#endif


	void state_machine(void){
		_bus->get_base()->state_machine();	// Beh nejnizsi vrstvy protokolu.
		enum_state_machine();				// Beh veci okolo enumerace.
		bin_state_machine();				// Beh veci k prenosu binarky.
		plus_state_machine();				// Beh obecne casti plusove vrstvy
	}



	bool is_ready(void){
		if(_bus->get_base()->is_ready()){
			return plus_all.state == PLUS_STATE_READY ? true : false;
		}else {
			return false;
		}
	}



#if defined(TARGET_BYZANCE_YODAG2)
	uint32_t get_update_status(void){
		uint32_t block_cnt = bin_block_cnt(plus_bin.y.len);
		PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] get_update_status: bin_block_cnt=%d\n", print_itf(), block_cnt);

		// Pro nulovou vratim nulu (ptz bych dale delil nulou).
		if(block_cnt == 0){
			return 0;
		}


		uint32_t temp = ((plus_bin.block_cntr + 1) * 100) / block_cnt;

		if((temp == 100) && (plus_bin.state_procenta == false)){
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] bin_state_procenta == false: nesmim dat 100, dam 99\n", print_itf());
			return 99;
		}

		PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] get_update_status: finished %d/100\n", print_itf(), temp);
		return temp;
	}
#endif


#if defined(TARGET_BYZANCE_WRLSKITG2)
	/*
	 * Vraci cas posledniho zacatku enumerace.
	 */
	uint32_t get_enum_repeat_time(void){
		// PROT_PLUS_TRACE("[PLUS] get_enum_repeat_time\n");
		return plus_enum.repeat_time;
	}

	void set_enum_repeat_time(uint32_t ii){
		// PROT_PLUS_TRACE("[PLUS] set_enum_repeat_time\n");
		plus_enum.repeat_time = ii;
	}
#endif

	void restart_enumeration(void){
		plus_enum.state = ENUM_STATE_STARTUP;
	}



    void attach_watchdog(Watchdog * wd){
        PROT_PLUS_TRACE("[PLUS][%s] attach_watchdog entered\n", print_itf());
        if(wd != NULL){
            _wd = wd;
            return;
        }
        PROT_PLUS_ERROR("[PLUS][%s] attach_watchdog failed\n", print_itf());
    }

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void attach_int_mem(IntMem * int_mem){
		PROT_PLUS_TRACE("[PLUS][%s] attach_int_mem\n", print_itf());
		_int_mem = int_mem;
	}
#endif

#if defined(TARGET_BYZANCE_YODAG2)
	void attach_ext_mem(ExtMem * ext_mem){
		PROT_PLUS_TRACE("[PLUS][%s] attach_ext_mem\n", print_itf());
		_ext_mem = ext_mem;
	}
#endif


	// Attach funkce na callbacky nahoru do byzance tridy uz na vytridene udalosti, tj. udalosti zajimave z pohledu byzance tridy.
	template<typename Tloc>
	void attach_sender_callback_rx_finished(Tloc *object, void (Tloc::*member)(uint8_t * data, uint16_t data_len, int16_t src_short_id)){
		_sender_callback_rx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_tx_finished(Tloc *object, void (Tloc::*member)(uint8_t * data, uint16_t data_len, int16_t src_short_id)){
		_sender_callback_tx_finished.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_overflow(Tloc *object, void (Tloc::*member)(uint8_t)) {
		_sender_callback_overflow.attach(object, member);
	}
	template<typename Tloc>
	void attach_sender_callback_tx_failed(Tloc *object, void (Tloc::*member)(uint8_t * data, uint16_t data_len, int16_t dest_short_id)) {
		_sender_callback_tx_failed.attach(object, member);
	}


	// Attach funkce na callbacky od enumeracniho procesu a prenosu binarky.
#if defined(TARGET_BYZANCE_YODAG2)
	template<typename Tloc>
	void attach_sender_callback_new_device_found(Tloc *object, void (Tloc::*member)(char *)) {
		_sender_callback_new_device_found.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_bin_failed(Tloc *object, void (Tloc::*member)(uint32_t, int16_t, BIN_TYPE)) {
		_sender_callback_bin_failed.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_beacon_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_beacon_tx_finished.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_beacon_tx_failed(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_beacon_tx_failed.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_enum_tx_failed(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_enum_tx_failed.attach(object, member);
	}



	template<typename Tloc>
	void attach_sender_callback_ping_tx_finished(Tloc *object, void (Tloc::*member)(void)) {
		_sender_callback_ping_tx_finished.attach(object, member);
	}

#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	template<typename Tloc>
	void attach_sender_callback_connection_change(Tloc *object, void (Tloc::*member)(int16_t)) {
		_sender_callback_connection_change.attach(object, member);
	}


	template<typename Tloc>
	void attach_sender_callback_binary_transfered(Tloc *object, void (Tloc::*member)(uint8_t)) {
		_sender_callback_bin_transfered.attach(object, member);
	}

	template<typename Tloc>
	void attach_sender_callback_ping_rx_finished(Tloc *object, void (Tloc::*member)(uint32_t, uint8_t)) {
		_sender_callback_ping_rx_finished.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	template<typename Tloc>
	void attach_sender_callback_beacon_rx_finished(Tloc *object, void (Tloc::*member)(uint32_t, uint8_t)) {
		_sender_callback_beacon_rx_finished.attach(object, member);
	}
#endif





	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Core veci plus vrstvy
	// ###
	// ###################################################################################################
	// ###################################################################################################
	inline void plus_state_machine(void){
		int16_t pom;

		// Mam co odesilat? Az uz predane z vyssi vrstvy nebo pozadavek z PLUSka (binarka, enumerace).
		// Zaporne cislo znaci, ze neni co odesilat a mohu tuto vetev preskocit.
		if((plus_scheduler_run() >= 0)){// && (plus_all.state ==  PLUS_STATE_READY)){
			PROT_PLUS_DEBUG("[PLUS][%s] ---------------- plus_state_machine ----------------\n", print_itf());

			// Zkusim to poslat a uvidim, jestli mela BASE vrstva volno.
			pom = _bus->template send_data(
					plus_all.config_pointer->data,
					plus_all.config_pointer->data_len,
					plus_all.config_pointer->short_id,
					plus_all.config_pointer->multiple,
					plus_all.config_pointer->need_ack,
					plus_all.config_pointer->tid);


			// nez se tady vyvovala nejaky tx failed, je treba pockat na to az se base uvolni aspon jednou, pak by slo prvek smazat
			// respektive v situaci, kdy odesilam balik binarky a pokusim se poslat v mezicase ping, oznami mi base, ze je busy - to je sice pravda
			// ale nemuzu ping hned vyradit z fronty - musim pockat, az si base dovyresila jednu vec a pak muzu zkouset dalsi.
			// dalo by se rict, ze je treba dat base nejaky cas pred zahozenim dane zpravy - ale zase ne nekonecne mnoho casu kvuli zamrzum.
			// je potreba drzet si ten ping v config_queue dokud se mi base aspon parkrat neuvolni - nemuzu ping vyradiz z fronty hnedka,
			// ve fronte se musi zpravy drzet aspon urcity cas (do miry bezpecne pro uvaznuti zpravy)



			// Povedlo se odeslani? Ano, kladna TID cisla jsou v poradku.
			if(pom > 0){
				PROT_PLUS_DEBUG("[PLUS][%s] Odeslano do base.. TID=%d\n", print_itf(), (int16_t) pom);
				plus_all.state = PLUS_STATE_BUSY_TX;
				PROT_PLUS_TRACE("[PLUS][%s] >>> BUSY TX 100\n", print_itf());

				//plus_all.base_to_plus_flag = false;		//plus_all.send_flag = false;
				plus_all.config_pointer->busy = false;		// Oznacim dany pozadavek za vyrizeny.
			}else{
				PROT_PLUS_ERROR("[PLUS][%s] Obsazeno.. ERR=%d, type=%d\n", print_itf(), (int16_t) pom, (int) plus_all.config_pointer->type);


				// Pokud je problemem prekroceni max. velikost, vyradim zpravu z fronty rovnou. Jine problemy by mely zmizet po case sami.
				if(pom == PROT_BASE_SEND_MAX_DATA_LEN){
					PROT_PLUS_ERROR("[PLUS][%s] send_data: max data length exceed (%d, max=%d)\n", print_itf(), plus_all.config_pointer->data_len, BASE_TRANSACTION_MAX_DATA_LEN );
				} else {
					// Pokud timeout jeste nevyprsel, nebudu zpravu predavat do procesu opakovaneho vysilani (nize).
					if(!(timeout_expired(plus_all.timer.read_ms(), plus_all.config_pointer->timeout, 1000))){
						PROT_PLUS_ERROR("[PLUS][%s] TIMEOUT QUEUE time now = %d, old time = %d\n", print_itf(), plus_all.timer.read_ms(), plus_all.config_pointer->timeout);

						Thread::wait(5);
						return;
					}
					PROT_PLUS_ERROR("[PLUS][%s] TIMEOUT QUEUE time now = %d, old time = %d - VYPRSEL, porkacuju\n", print_itf(), plus_all.timer.read_ms(), plus_all.config_pointer->timeout);
				}

				print_data_type(plus_all.config_pointer->type);

				// Podle typu dat se postavim k opakovanemu cekani.
				switch(plus_all.config_pointer->type){
					case PLUS_TYPE_USER:

						PROT_PLUS_ERROR("[PLUS][%s] PLUS_TYPE_USER %d/%d.\n\n", print_itf(), plus_all.base_to_plus_cntr, PLUS_BASE_ATTEMPT_USER);
						// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
						plus_all.base_to_plus_cntr++;

						// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
						// Zaroven zavolam callback vyse, ptz se to nepovedlo.
						if(plus_all.base_to_plus_cntr > PLUS_BASE_ATTEMPT_USER){
							PROT_PLUS_ERROR("[PLUS][%s] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(), plus_all.base_to_plus_cntr);
							if(_sender_callback_tx_failed){
								// fixme prvni parametr a jeho validnost?
								_sender_callback_tx_failed.call(plus_all.config_pointer->data, (uint16_t) plus_all.config_pointer->data_len, plus_all.config_pointer->short_id);
							}
							plus_all.config_pointer->busy = false;
						    plus_all.state = PLUS_STATE_READY;
							PROT_PLUS_TRACE("[PLUS][%s] >>> READY 2\n", print_itf());
						}
						break;

					case PLUS_TYPE_ENUM:
#if defined(TARGET_BYZANCE_YODAG2)
						// Cokoliv, co se Yodovi nepovede pri enuemraci poslat, nebudu resit.
						// Necham Device to zopakovat a bude klid.
						plus_all.config_pointer->busy = false;
						plus_all.state = PLUS_STATE_READY;
						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 4 B\n", print_itf());
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
						PROT_PLUS_ENUM_ERROR("[PLUS][%s] Obsazeno.. enumerace, kaslat na to.\n", print_itf());
						// Zrusim enumeracni pokusu
						plus_enum_process_failed_operation();	// Fce enum_state_machine() se o dalsi pokus postara sama.
						plus_all.config_pointer->busy = false;					// Uz nechci nic posilat.
						plus_all.state = PLUS_STATE_READY;			// FIXME  ma to tady byt? nove jsem to sem pridal 05012017
						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 4\n", print_itf());
#endif
						break;

					case PLUS_TYPE_BIN:
#if defined(TARGET_BYZANCE_YODAG2)
						// Inkrementuju pocitadlo cekacich pokus (mazano je ve fci, ktera nastavuje flag plus_send).
						plus_all.base_to_plus_cntr++;

						// Pokud vyprsel pocet pokuso cekani, resim to. Jinak vyskakuji ze stavove masiny a budu to zkouset znovu v pristim behu.
						// Zde NEVOLAM callback vyse, ale oblouzi si to prenos binarky sam.
						if(plus_all.base_to_plus_cntr > PLUS_BASE_ATTEMPT_BIN){
							PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Nepovedlo se odeslat data (base stale obsazeno, %d).\n\n", print_itf(), plus_all.base_to_plus_cntr);
							plus_all.config_pointer->busy = false;
							plus_bin.y.wait_for_base = false;	// Base vrstva dokoncila prenos balicku, PLUSko muze zacit s dalsim balickem.
						}
#endif
						break;
					case PLUS_TYPE_BEACON:
						plus_all.config_pointer->busy = false;
						plus_beacon_callback_tx_failed();

						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 5\n", print_itf());
						break;
					case PLUS_TYPE_PING:
						plus_all.config_pointer->busy = false;

						plus_ping_callback_tx_failed();
						PROT_PLUS_TRACE("[PLUS][%s] >>> READY 6\n", print_itf());
						break;
					default:
						PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ A (%d)\n\n", print_itf(), plus_all.config_pointer->type);
				}
			}

		}

	}

	int16_t plus_scheduler_run(){
		// Vyberu ze vsech nabufferovanych pozadavku ten s nejvyssi prioritou.
		plus_all.config_pointer = plus_config_select_transaction();


		// Hodnot NULL znaci, ze neni co posilat. Jinak preskakuji podminku a jdu dal.
		if (plus_all.config_pointer == NULL){
			return -1;
		}

		// Kdyz je to binarka, zaradim cekani a poskytnu ostatnim na sbernici prostor pro komunikaci.
		if(plus_all.config_pointer->type == PLUS_TYPE_BIN){
			Thread::wait(PLUS_SEND_BIN_WAIT);
		}

		// Print stavu celeho bufferu
		print_config_queue();

		// Debug vypis vybranneho datoveho typu
		print_data_type((PLUS_DATA_TYPE) plus_all.config_pointer->type);

		// Mam co poslat, vynuluju si pocateni hodnoty nastavim startovni flag.
		plus_all.base_to_plus_cntr = 0;

		return plus_all.config_pointer->tid;
	}




	int16_t plus_scheduler_add(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const bool multiple = false, const bool need_ack = true){
		// Kontrola vstupnich parametru.
		if(head_plus_data == NULL){
			PROT_PLUS_ERROR("[PLUS][%s] plus_scheduler_add - NULL trans_data\n", print_itf());
			return -1;
		}

		PROT_PLUS_TRACE("[PLUS][%s] plus_scheduler_add entered (type=%d, data_len=%d, dest_id=0x%02X, multiple=%d, need_ack=%d)\n", print_itf(), type, data_len, dest_id, multiple, need_ack);
		print_data_type(type);

		// Nakopiruju data do config struktury s jednotlivymi prenosovymi typy.
		// Neuspech znamena uz naplnenou datovy config pro dany typ dat.
		int16_t tx_id = plus_queue_copy(head_plus_data, data_len, type, dest_id, multiple, need_ack);
		if(tx_id < 0){
			PROT_PLUS_WARNING("[PLUS][%s] plus_scheduler_add - plus_config_copy failed\n", print_itf());
			return -2;
		}

		PROT_PLUS_TRACE("[PLUS][%s] plus_scheduler_add OK, TID=%d\n", print_itf(), tx_id);
		return tx_id;
	}


	// data_len - delka dal, co bych chtel poslat (delka MSG s JSON, velikost ping prikazu atd)
	int16_t plus_queue_copy(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const bool multiple = false, const bool need_ack = true){
		// Zpracovavam jen pokud dana struktura je volna.
		if(plus_queue_busy(type)){
			PROT_PLUS_DEBUG("[PLUS][%s] plus_queue_copy - config_queue IS busy (%d)\n", print_itf(), (int) type);
			return -2;
		}

		// Vyplnim si ridici informace pro prenos.
		plus_all.config_queue[type].busy     = true;
		plus_all.config_queue[type].data_len = data_len;	// Delka prenasecnych dat + overhead Plus vrstvy
		plus_all.config_queue[type].short_id = dest_id;
		plus_all.config_queue[type].multiple = multiple;
		plus_all.config_queue[type].need_ack = need_ack;
		plus_all.config_queue[type].type 	 = type;
		plus_all.config_queue[type].timeout	 = plus_all.timer.read_ms();
		plus_all.config_queue[type].tid 	 = rand() % 4096;		// Na ID transakce mam 12b.*/

		// Ulozim veci, co se maji opravdu poslat pres sbernici.
		plus_all.config_queue[type].data    = (uint8_t *) head_plus_data;

		// Vracim pridelene TID transakce.
		return plus_all.config_queue[type].tid;
	}



	bool plus_queue_busy(PLUS_DATA_TYPE type){
		PROT_PLUS_TRACE("[PLUS][%s] plus_queue_busy\n", print_itf());

		// Debug vypis vstupni hodnoty.
		//print_data_type(type);

		// Zpracovavam jen validni typy dat.
		if((type != PLUS_TYPE_USER) && (type != PLUS_TYPE_BIN) && (type != PLUS_TYPE_ENUM) && (type != PLUS_TYPE_PING) && (type != PLUS_TYPE_BEACON)){
			PROT_PLUS_ERROR("[PLUS][%s] plus_config_copy - invalid input (%d)\n", print_itf(), (int) type);
			return true;
		}

		// Podivam se, jestli je dany typ uz aktualne zaplneny.
		if(plus_all.config_queue[type].busy){
			PROT_PLUS_DEBUG("[PLUS][%s] plus_queue_busy - type IS busy\n", print_itf());
			return true;
		}

		PROT_PLUS_DEBUG("[PLUS][%s] plus_queue_busy - type NOT busy\n", print_itf());
		return false;
	}




	AllTransactionConfigStructTypeDef * plus_config_select_transaction(void){
		if(plus_all.config_queue[PLUS_TYPE_PING].busy){
			return &plus_all.config_queue[PLUS_TYPE_PING];
		} else if(plus_all.config_queue[PLUS_TYPE_ENUM].busy){
			return &plus_all.config_queue[PLUS_TYPE_ENUM];
		} else if(plus_all.config_queue[PLUS_TYPE_BEACON].busy){
			return &plus_all.config_queue[PLUS_TYPE_BEACON];
		} else if(plus_all.config_queue[PLUS_TYPE_USER].busy){
			return &plus_all.config_queue[PLUS_TYPE_USER];
		} else if(plus_all.config_queue[PLUS_TYPE_BIN].busy){
			return &plus_all.config_queue[PLUS_TYPE_BIN];
		}
		return NULL;
	}



	void print_config_queue(void){
		PROT_PLUS_INFO("[PLUS][%s] print config queue STATUS: ", print_itf());
		uint8_t i = 0;

		if(plus_all.config_queue[PLUS_TYPE_USER].busy){
			PROT_PLUS_INFO("USER=%4d, ", plus_all.config_queue[PLUS_TYPE_USER].tid);
			i++;
		}else{
			PROT_PLUS_INFO("USER=    , ");
		}

		if(plus_all.config_queue[PLUS_TYPE_ENUM].busy){
			PROT_PLUS_INFO("ENUM=%4d, ", plus_all.config_queue[PLUS_TYPE_ENUM].tid);
			i++;
		}else{
			PROT_PLUS_INFO("ENUM=    , ");
		}
		if(plus_all.config_queue[PLUS_TYPE_BIN].busy){
			PROT_PLUS_INFO("BIN=%4d, ", plus_all.config_queue[PLUS_TYPE_BIN].tid);
			i++;
		}else{
			PROT_PLUS_INFO("BIN=    , ");
		}
		if(plus_all.config_queue[PLUS_TYPE_BEACON].busy){
			PROT_PLUS_INFO("BEACON=%4d, ", plus_all.config_queue[PLUS_TYPE_BEACON].tid);
			i++;
		}else{
			PROT_PLUS_INFO("BEACON=    , ");
		}
		if(plus_all.config_queue[PLUS_TYPE_PING].busy){
			PROT_PLUS_INFO("PING=%4d\n", plus_all.config_queue[PLUS_TYPE_PING].tid);
			i++;
		}else{
			PROT_PLUS_INFO("PING=    \n");
		}

		if(i > 1){
			PROT_PLUS_INFO("\n[PLUS][%s] OBASAZENO VICE CASTI QUEUE\n\n\n", print_itf());
		}
	}



	// Fce je volana z BASE vrtvy.
	void plus_core_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s]  ***plus_core_callback_TX_finished***\n", print_itf());
		PROT_PLUS_DEBUG("[PLUS][%s] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s] TransferAll: crc=0x%02X, len=%d, type=%d\n", print_itf(), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				plus_user_callback_tx_finished(tx_data);
				break;
			case PLUS_TYPE_ENUM:
				plus_enum_callback_tx_finished((EnumTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Tx finished: len=%dB, TID=%d\n", print_itf(), tx_data->data_len, tx_data->tid);
				plus_bin_callback_tx_finished(NULL);
				break;
			case PLUS_TYPE_BEACON:
				plus_beacon_callback_tx_finished();
				break;
			case PLUS_TYPE_PING:
				plus_ping_callback_tx_finished();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ B (%d)\n\n", print_itf(), loc->item.bType);
		}
	}




	// Fce je volana z BASE vrtvy.
	void plus_core_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s] ***plus_callback_RX_finished***\n", print_itf());
		PROT_PLUS_DEBUG("[PLUS][%s] PureRxData: :len=%dB, src_id=0x%03X, TID=%03d, picked=%d, time=%d\n", print_itf(), rx_data->data_buff_filled, rx_data->src_short_id, rx_data->tid, rx_data->picked_up, rx_data->time);

		plus_all.state = PLUS_STATE_BUSY_RX;	// Reknu si, ze prijimam.
		PROT_PLUS_TRACE("[PLUS][%s] >>> RX 7\n", print_itf());

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				plus_user_callback_rx_finished(rx_data);
				break;
			case PLUS_TYPE_ENUM:
				plus_enum_callback_rx_finished((EnumTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_BIN_INFO("\n[PLUS][%s][BIN] RX finished: TID=%d\n", print_itf(), rx_data->tid);
				plus_bin_callback_rx_finished((BinTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_BEACON:
				plus_beacon_callback_rx_finished((ServiceTransactionStructTypeDef *)loc->all);
				break;
			case PLUS_TYPE_PING:
				plus_ping_callback_rx_finished((ServiceTransactionStructTypeDef *)loc->all);
				break;
			default:
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 8\n", print_itf());
				PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ C (%d)\n", print_itf(), loc->item.bType);
		}

		// Data jsem si vyzvedl
		rx_data->picked_up = PICKED_UP_STATES_DATA_PICKED;
	}

	// Fce je volana z BASE vrtvy.
	void plus_core_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s] Tx failed\n", print_itf());
		PROT_PLUS_DEBUG("[PLUS][%s] PureTxData: :len=%dB, dest_id=0x%03X, TID=%d\n", print_itf(), tx_data->data_len, tx_data->dest_short_id, tx_data->tid);

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;
		PROT_PLUS_DEBUG("[PLUS][%s] TransferAll: crc=0x%02X, len=%d, type=%dB\n", print_itf(), loc->item.bCRC, loc->item.bLen, loc->item.bType);

		// Vytahnu si typ dat a podle toho pokracuju dal.
		switch(loc->item.bType){
			case PLUS_TYPE_USER:
				plus_user_callback_tx_failed(tx_data);
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_BIN_INFO("\n[PLUS][%s][BIN] Tx Failed: len=%dB, TID=%d\n", print_itf(), tx_data->data_len, tx_data->tid);
				plus_bin_callback_tx_failed();
				break;
			case PLUS_TYPE_ENUM:
				plus_enum_callback_tx_failed();
				break;
			case PLUS_TYPE_BEACON:
				plus_beacon_callback_tx_failed();
				break;
			case PLUS_TYPE_PING:
				plus_ping_callback_tx_failed();
				break;
			default:
				PROT_PLUS_ERROR("[PLUS][%s] ERROR - neplatny data typ D (%d)\n", print_itf(), loc->item.bType);
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 9\n", print_itf());
		}
	}


	// Fce je volana z BASE vrtvy.
	void plus_core_callback_overflow(void){
		// Toto by se nemelo nikdy stat, ptz kazdy RxFinished callback data hnedka vyzvedne, zpracuje a vymaze flag.
		PROT_PLUS_TRACE("[PLUS][%s] overflow: v BASE pretekl RX buffer - nestihla se vyzvednou data prenesena protokolem.\n\n");
		if(_sender_callback_overflow){
			_sender_callback_overflow.call(OVERFLOW_ERR_PLUS_LVL);	// Overflow pochazi z nizsi vrstvy protokolu (BASE/PLUS).
		}
	}




	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### User data (MQTT msg) zprostedkovana nadrazenym Senderem
	// ###
	// ###################################################################################################
	// ###################################################################################################
	void plus_user_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_TRACE("[PLUS][%s] Rx finished\n", print_itf());;

		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)rx_data->data;
		if(_sender_callback_rx_finished){
			_sender_callback_rx_finished.call(loc->item.data, (uint16_t)loc->item.bLen, rx_data->src_short_id);	// Zavolam callback nahoru.
		}
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 10\n", print_itf());
	}


	void plus_user_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("[PLUS][%s] Tx finished\n", print_itf());
		if(_sender_callback_tx_finished){
			_sender_callback_tx_finished.call(((CommonTransactionStructTypeDef *)tx_data)->item.data,
					(uint16_t) ((CommonTransactionStructTypeDef *)tx_data)->item.bLen,
					(int16_t) tx_data->dest_short_id);	// Zavolam callback nahoru
		}
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 11\n", print_itf());
	}


	void plus_user_callback_tx_failed(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_TRACE("\n[PLUS][%s] Tx failed - user (%d/%d)\n", print_itf(), plus_all.user_tx_failed_cntr, PLUS_SEND_FAILED_USER);
		// Pri prenosu USER dat (tj. MQTT zprava) doslo k chybe a cela zprava se nedorucila.
		// Po nevydarenem odeslani to zkusim jeste znovu a az pak to hlasim nahoru jako chybu.
		if(plus_all.user_tx_failed_cntr < PLUS_SEND_FAILED_USER){
			Thread::wait(TIMEOUT_BUS_IDLE + (rand() % 25));
			//plus_all.config_pointer->busy = false;
			//int16_t tid = plus_scheduler_add(plus_all.config_pointer->data, plus_all.config_pointer->data_len, plus_all.config_pointer->type, plus_all.config_pointer->short_id, plus_all.config_pointer->multiple, plus_all.config_pointer->need_ack);

			//int16_t tid = plus_scheduler_add(plus_all.config_queue[PLUS_TYPE_USER].data, plus_all.config_queue[PLUS_TYPE_USER].data_len, PLUS_TYPE_USER, plus_all.config_queue[PLUS_TYPE_USER].short_id, plus_all.config_queue[PLUS_TYPE_USER].multiple, plus_all.config_queue[PLUS_TYPE_USER].need_ack);


			int16_t tid = plus_scheduler_add(tx_data->data, (int16_t)tx_data->data_len, PLUS_TYPE_USER, tx_data->dest_short_id, false, tx_data->need_ack);


			plus_all.user_tx_failed_cntr++;
			PROT_PLUS_INFO("[PLUS][%s] OPAKUJI CELOU TRANSAKCI ZNOVU (%d/%d), TID=%d %s\n", print_itf(), plus_all.user_tx_failed_cntr, PLUS_SEND_FAILED_USER, tid, tid > 0 ? "" : "___ chyba v TID___");
			return;
		}

		// Bohuzel se mi to ani opakovane nepovedlo dorucit, nahlasim problem nahoru.
		CommonTransactionStructTypeDef * loc = (CommonTransactionStructTypeDef *)tx_data->data;

		if(_sender_callback_tx_failed){
			_sender_callback_tx_failed.call(loc->item.data, loc->item.bLen, tx_data->dest_short_id);
		}
		plus_all.state = PLUS_STATE_READY;	// Uvolnim PLUS vrstvu k dalsimu prenosu.
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 12\n", print_itf());
	}






	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Service veci plus vrstvy (Beacon, Ping)
	// ###
	// ###################################################################################################
	// ###################################################################################################
	int16_t send_service(const uint32_t payload_address, const uint8_t index, const PLUS_DATA_TYPE type){
#if (PROT_PLUS_BEACON_DEBUGGING_LEVEL >  DEBUG_LEVEL_NONE)
		PROT_PLUS_BEACON_TRACE("[%s][----] Send Service\n", print_itf());
#elif (PROT_PLUS_PING_DEBUGGING_LEVEL >  DEBUG_LEVEL_NONE)
		PROT_PLUS_PING_TRACE("[%s][----] Send Service\n", print_itf());
#endif


		// Je plus vrstva obsazena?
		/*if(plus_all.state != PLUS_STATE_READY){		// fixme presunout jinam
			return -50;	// Obsazeno..
		}
		plus_all.state = PLUS_STATE_BUSY_TX;
		PROT_PLUS_TRACE("[PLUS][%s] >>> TX 19\n", print_itf());*/


		// Zpracuju jen tyto datove typy.
		if((type != PLUS_TYPE_BEACON) && (type != PLUS_TYPE_PING)){
			return -51;
		}
		//Pokud dana struktura obsazena, zadna data neprevezmu.
		if(plus_queue_busy(type)){
			return -52;
		}

		if(type == PLUS_TYPE_PING){
			PROT_PLUS_PING_DEBUG("[PLUS][%s] Send PING: 0x%08X, %d\n", print_itf(), payload_address, index);
			plus_all.transaction_ping.item.address = payload_address;
			plus_all.transaction_ping.item.index = index;

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_ping.item.head.item.bType = PLUS_TYPE_PING;
			plus_all.transaction_ping.item.head.item.bLen = sizeof(ServiceTransactionStructTypeDef);
			plus_all.transaction_ping.item.head.item.bCRC = 0;	// todo doplnit crc

			// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
			return plus_scheduler_add(plus_all.transaction_ping.all, sizeof(ServiceTransactionStructTypeDef), PLUS_TYPE_PING, SHORT_ID_BROADCAST, false, false);
		}
		if(type == PLUS_TYPE_BEACON){
			PROT_PLUS_BEACON_DEBUG("[PLUS][%s] Send PING: 0x%08X, %d\n", print_itf(), payload_address, index);
			plus_all.transaction_beacon.item.address = payload_address;
			plus_all.transaction_beacon.item.index = index;

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_beacon.item.head.item.bType = PLUS_TYPE_BEACON;
			plus_all.transaction_beacon.item.head.item.bLen = sizeof(ServiceTransactionStructTypeDef);
			plus_all.transaction_beacon.item.head.item.bCRC = 0;	// todo doplnit crc

			// Predam pointer na CISTA + PLUS HLAVICKU ke zpracovani.
			return plus_scheduler_add(plus_all.transaction_beacon.all, sizeof(ServiceTransactionStructTypeDef), PLUS_TYPE_BEACON, SHORT_ID_BROADCAST, false, false);
		}
		return -53;

/*		// Hodim enum. data do struktury plusove vrstvy
		plus_all.transaction.item.bType = (type == PLUS_TYPE_BEACON ? PLUS_TYPE_BEACON : PLUS_TYPE_PING);		// Ping, nebo beacon.
		memcpy(plus_all.transaction_user.item.data, data.all, sizeof(ServiceTransactionStructTypeDef)); 						// Nakopiruju, co enum. vrstva chce poslat
		plus_all.transaction.item.bLen = sizeof(ServiceTransactionStructTypeDef) + PROT_PLUS_PCKT_HEAD_LEN;				/// Delka = cista data + overhead plus vrstvy.
		plus_all.transaction.item.bCRC = calc_crc(&plus_all.transaction_common.all[1], plus_all.transaction_user.item.bLen);				// Dopocitam CRC a ulozi */
	}


	void plus_beacon_callback_tx_finished(void){
		PROT_PLUS_BEACON_TRACE("[PLUS][BEACON][%s] Tx Finished %s\n", print_itf());
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_beacon_tx_finished){
			_sender_callback_beacon_tx_finished.call();
		}
#endif
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 13\n", print_itf());
	}

	void plus_beacon_callback_rx_finished(ServiceTransactionStructTypeDef * var){
		BYZANCE_UNUSED_ARG(var);
		PROT_PLUS_BEACON_TRACE("[PLUS][BEACON][%s] Rx Finished\n", print_itf());
#if defined(TARGET_BYZANCE_WRLSKITG2)
		PROT_PLUS_BEACON_TRACE("[PLUS][BEACON][%s] Pred volanim caalbacku\n", print_itf());

		if(_sender_callback_beacon_rx_finished){
			_sender_callback_beacon_rx_finished.call(var->item.address, var->item.index);
		}
#endif
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 14\n", print_itf());
	}

	void plus_beacon_callback_tx_failed(void){
		PROT_PLUS_BEACON_TRACE("[PLUS][BEACON][%s] Tx failed\n", print_itf());
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_beacon_tx_failed){
			_sender_callback_beacon_tx_failed.call();
		}
#endif
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 15\n", print_itf());
	}



	void plus_ping_callback_tx_finished(void){
		PROT_PLUS_PING_TRACE("[PLUS][PING][%s] Tx Finished\n", print_itf());
#if defined(TARGET_BYZANCE_YODAG2)
		if(_sender_callback_ping_tx_finished){
			_sender_callback_ping_tx_finished.call();
		}
#endif
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 16\n", print_itf());
	}


	void plus_ping_callback_rx_finished(ServiceTransactionStructTypeDef * var){
		PROT_PLUS_PING_TRACE("[PING][%s] Rx Finished\n", print_itf());
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		if(_sender_callback_ping_rx_finished){
			_sender_callback_ping_rx_finished.call(var->item.address, var->item.index);
		}
#endif
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 17\n", print_itf());
	}


	void plus_ping_callback_tx_failed(void){
		PROT_PLUS_PING_TRACE("[PING][%s] Tx Failed\n", print_itf());;
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 18\n", print_itf());
	}






	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Proces enumerace
	// ###
	// ###################################################################################################
	// ###################################################################################################
	inline void enum_state_machine(void){
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		//EnumTransactionStructTypeDef		temp_enum_pckt;

#if defined(TARGET_BYZANCE_WRLSKITG2)
		// Mam navratit na vychozi komunikacni HW adresu bezdratu?
		if((plus_enum.radio_back_bool) && (timeout_expired(plus_all.timer.read_ms(), plus_enum.radio_back_time, 300))){
			plus_enum.radio_back_bool = false;
			_bus->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
			_bus->get_pckt()->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
		}
#endif


		// Je enumerace uz hotova?
		if(plus_enum.state == ENUM_STATE_FINISHED){
			return;	// Ano, koncim zde.
		}

		// Po startu zarizeni pockam nejaky cas a pak zacnu zkouset enumeraci.
		if(plus_enum.state == ENUM_STATE_STARTUP){
#if defined(TARGET_BYZANCE_WRLSKITG2)
			// Na service adresy drzim pusu, tj. dokud jsem nechytil beacon s adresou, nic nedelam.
			if(_bus->get_pckt()->get_nrf_tx_address() == RADIO_NRF_ADDRESS_SERVICE){
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM][DEV] my_radio_address=0x%08X, service=0x%08X\n", print_itf(),_bus->get_pckt()->get_nrf_tx_address(), RADIO_NRF_ADDRESS_SERVICE);
#endif
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM][DEV] ENUM_STATE_STARTUP\n", print_itf());

			plus_enum.repeat = 0;							// Init. promennych.
			plus_enum.repeat_time = plus_all.timer.read_ms();

			LedModule::set(LED_ID_RED, 1);
			Thread::wait(rand() % (ID_REPEAT_PERIOD/2));
			LedModule::set(LED_ID_RED, 0);
			plus_enum.state = ENUM_STATE_NONE;
		}

		// Postaram se o selhanou enumeraci
		if(plus_enum.state == ENUM_STATE_FAILED){
			// Zmenim si adresu na vychozi.
			_bus->get_base()->set_my_short_id(SHORT_ID_DEV_DEF);

			// Hodim se do stavu ready, abych nic neblokoval.
			//plus_state = PLUS_STATE_READY;	// Tady to nechci cyklicky hazet do ready - do ready staci jednou pri nastaveni enum_state = ENUM_STATE_FAILED


			// Vyprsel timeout? Zkusim to znovu.
			if(timeout_expired(plus_all.timer.read_ms(), plus_enum.repeat_time, ID_REPEAT_PERIOD + plus_enum.repeat_time_rand)){
				plus_enum.repeat++;
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] ENUM_STATE_FAILED - timeout passed\n", print_itf());

				// Kdyz prekrocim pocet pokusu, uz se na to vykaslu.
				if(plus_enum.repeat > (ID_REPEAT_ATTEMPT - 1)){
					plus_enum.state = ENUM_STATE_FINISHED;
					//plus_state = PLUS_STATE_READY;

#if defined(TARGET_BYZANCE_WRLSKITG2)
					// Bezdrat nahodim zpet do SERVICE adresy, aby mohl chytit dalsi beacon.
					_bus->get_pckt()->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
					_bus->get_pckt()->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
#endif
					PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] Vycerpany vsechny pokusy o enumeraci, device mrtvy.", print_itf());
					return;
				}

				// Zkusim to cele znovu.
				plus_enum.state = ENUM_STATE_NONE;
			}
		}


		// Jeste jsem s ni ani nezacal?
		if(plus_enum.state == ENUM_STATE_NONE){
			// Jeli plus vrstva volna, zaberu si ji a zacnu s enumeraci.
			/*if(plus_all.state != PLUS_STATE_READY){ // fixme pryc?
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] vrstva zabrana, neposouvam se v enumeraci dale.\n", print_itf());
				Thread::wait(1);
				return;		// Volna neni, nebudu se posouvat na dalsi fazi enumerace, zkusim priste znovu.
			}*/

			PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM][DEV] ENUM_STATE_NONE\n", print_itf());
			//plus_all.state = PLUS_STATE_BUSY_TX;
			plus_enum.state = ENUM_STATE_PROGRESS;	// Zacnu
			//PROT_PLUS_TRACE("[PLUS][%s] >>> TX 21 A\n", print_itf());


			plus_enum.repeat_time = plus_all.timer.read_ms();	// Od toho se taky odviji, jestli si adresu poslanou beaconem necham ci nikoliv.
			plus_enum.repeat_time_rand = rand() % (ID_REPEAT_PERIOD/2);	// Nageneruju si nahodne cekani pro priste.

			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][DEV] Enumerace zacala %d/%d, rand_time=%d\n", print_itf(), plus_enum.repeat + 1, ID_REPEAT_ATTEMPT, plus_enum.repeat_time_rand);

			// Ziskam sve FULL ID a ulozim ho do struktury.
			char pole[30];
			//get_full_id((char *) temp_enum_pckt.item.dev_full_id);
			get_full_id(pole);
			pole[FULL_ID_LENGTH] = '\0';
			/*strncpy((char *) temp_enum_pckt.item.full_id, pole, FULL_ID_LENGTH + 1);

			temp_enum_pckt.item.full_id[FULL_ID_LENGTH] = '\0';
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][DEV] Pole Full ID = %s.\n", print_itf(), pole);
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][DEV] My Full ID = %s.\n", print_itf(), (char *) plus_all.transaction_enum.item.full_id);

			// Jde o prvni krok enumerace.
			temp_enum_pckt.item.step = ID_EXCHANGE_STEP_1;
			temp_enum_pckt.item.short_id = SHORT_ID_DEV_ENUM;
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_EN;

			// Hodim enum. data do struktury plusove vrstvy
			plus_all.transaction.item.bType = PLUS_TYPE_ENUM;	// Jsou to data enum. vrstvy
			memcpy(plus_all.transaction_common.item.data, temp_enum_pckt.all, sizeof(EnumTransactionStructTypeDef)); 	// Nakopiruju, co enum. vrstva chce poslat
			plus_all.transaction.item.bLen = sizeof(EnumTransactionStructTypeDef) + PROT_PLUS_PCKT_HEAD_LEN;	// Delka = cista data + overhead plus vrstvy.
			plus_all.transaction.item.bCRC = calc_crc(&plus_all.transaction_common.all[1], plus_all.transaction_user.item.bLen);		// Dopocitam CRC a ulozi
*/



			strncpy((char *) plus_all.transaction_enum.item.full_id, pole, FULL_ID_LENGTH + 1);
			plus_all.transaction_enum.item.full_id[FULL_ID_LENGTH] = '\0';
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][DEV] Pole Full ID = %s.\n", print_itf(), pole);
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][DEV] My Full ID = %s.\n", print_itf(), (char *) plus_all.transaction_enum.item.full_id);

			// Jde o prvni krok enumerace.
			plus_all.transaction_enum.item.step = ID_EXCHANGE_STEP_1;
			plus_all.transaction_enum.item.short_id = SHORT_ID_DEV_ENUM;
			plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_EN;

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			plus_all.transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			plus_all.transaction_enum.item.head.item.bCRC = 0x50;	// todo doplnit crc


			bool pom = _bus->get_base()->is_ready();
			if(!pom){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] Base NOT ready A (%d).\n", print_itf(), pom);
				//plus_all.state = PLUS_STATE_READY;	// Hodim se do ready, abych mohl do tohoto case vstoupit znovu.
				//PROT_PLUS_TRACE("[PLUS][%s] >>> TX 21 B\n", print_itf());
				return;
			}

			// Smazu doted vsechny prijate pckty.
			_bus->get_base()->clear_pckt_buffers();

			// Zmenim si moje short ID.
			_bus->get_base()->set_my_short_id(SHORT_ID_DEV_ENUM);


			// Druha kontrola.
			pom = _bus->get_base()->is_ready();
			if(!pom){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] Base NOT ready B (%d).\n", print_itf(), pom);
				//plus_all.state = PLUS_STATE_READY;		// Hodim se do ready, abych mohl do tohoto case vstoupit znovu.
				plus_enum.state = ENUM_STATE_FAILED;		// todo pridal jsem 160217- ckema od toho mensi kolize n asbernici diky preladeni se na default short id pri neuspesnem pokusu
				//PROT_PLUS_TRACE("[PLUS][%s] >>> TX 21 C\n", print_itf());
				return;
			}

			// Odeslu to ven z Device - pokud to selhalo, rovnou se na to vykaslu
			if(plus_scheduler_add(plus_all.transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, SHORT_ID_YODA, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
				plus_enum.state = ENUM_STATE_FAILED;

				// Hodim se do stavu ready, abych nic neblokoval.
				//PROT_PLUS_TRACE("[PLUS][%s] >>> READY 21 D\n", print_itf());
				//plus_all.state = PLUS_STATE_READY;
			}
		}


		if(plus_enum.state == ENUM_STATE_PROGRESS){
			// Pokud jsem od posledniho zacatku enumerace jeste v progressu, pravdepodobne se to pokazilo. Zacnu znova.
			if(timeout_expired(plus_all.timer.read_ms(), plus_enum.repeat_time, ID_REPEAT_PERIOD - ID_REPEAT_PERIOD / 4)){
				plus_enum.state = ENUM_STATE_FAILED;

				// Hodim se do stavu ready, abych nic neblokoval.
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 20 A\n", print_itf());
				plus_all.state = PLUS_STATE_READY;
			}
		}
#endif
	}


	/**
	 * Pripraveni promennych na znovuopakovani enuemrace (enum state machine to odstaruje sam).
	 */
	void plus_enum_process_failed_operation(void){
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Enum process failed\n", print_itf());

		plus_enum.state = ENUM_STATE_FAILED;

		// Smazu doted vsechny prijate pckty.
		_bus->get_base()->clear_pckt_buffers();

		// Zmenim si adresu na klidovou (neenumeracni).
		_bus->get_base()->set_my_short_id(SHORT_ID_DEV_DEF);
	}


	/**
	 * Odstartuje vynucenou enumeraci (jeji opakovani).
	 * Kdyz na odesilani teto zpravy nevyjde cas (BASE porad obsazena), neresi se to.
	 * Bude na vyssi vrstve, aby si to zopakovala. Taky tyto prikazy posilam bez ACK.
	 *
	 * Zprava funguje jak na unicast, tak broadcast.
	 */
	uint8_t plus_enum_force(bool broadcast, bool brute, int16_t device_index){
#if defined(TARGET_BYZANCE_YODAG2)
		bool 						need_ack;
		char 						pole[30];
		char* 						full_id = NULL;
		StateEnum_TypeDef 			dev_state;
		//EnumTransactionStructTypeDef	temp_enum_pckt;
		int16_t 					dest_short_id;
		ItfEnum_TypeDef 			itf;
		//ENUM_PCKT_TYPE				type;

		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Enum force\n", print_itf());


		// Kdyz je PLUS vrstva obsazena, kaslu na to.
		/*if(plus_all.state != PLUS_STATE_READY){
			return 1;
		}
		//enum_state = ENUM_STATE_PROGRESS;  Na yodovi je to nezajimava promenna
		plus_all.state = PLUS_STATE_BUSY_TX;	// PLUS vrstva je zaneprazdnena
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> TX 22\n", print_itf());*/

		// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
		if(DevList::lock() != DEVLIST_OK){
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] DevList::lock() failed\n", print_itf());
			return 6;
		}
		PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 1\n", print_itf());


		if(broadcast) {
			if(brute) {
				plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_BROADCAST_BRUTE;
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] ENUM_PCKT_TYPE_BROADCAST_BRUTE\n", print_itf());
			} else {
				plus_all.transaction_enum.item.type == ENUM_PCKT_TYPE_BROADCAST_SOFT;
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] ENUM_PCKT_TYPE_BROADCAST_SOFT\n", print_itf());
			}
			need_ack = false;
			dest_short_id = SHORT_ID_BROADCAST;	//SHORT_ID_DEV_DEF;
		} else {
			if (DevList::get_short_id_at_index(&dest_short_id, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] short id se NEPODARILo zjistit!\n\n", print_itf());
				//plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 46 A\n", print_itf());
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 1 A\n", print_itf());
				return 5;
			}


			if (DevList::get_itf_at_index(&itf, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] interface se NEPODARILo zjistit!\n\n", print_itf());
				//plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 46 B\n", print_itf());
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 1 B\n", print_itf());
				return 7;
			}


			// Kontrola a inkrementace hodnoty activity cntru.
			unsigned char activity_cntr = 0;
			if(DevList::get_activity_cntr_at_index(&activity_cntr, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] DevList ERROR.\n", print_itf());
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s] 4\n", print_itf());
				return 10;
			}

			StateEnum_TypeDef	state;
			if(DevList::get_state_at_index(&state, device_index) != DEVLIST_OK){
				PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 46 C\n", print_itf());
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s] 4\n", print_itf());
				return 11;
			}


			// FIXME posledni OR je nove pridany - tezko rict, jak se to v praxi chova
			// FIXME posledni OR je nove pridany - tezko rict, jak se to v praxi chova
			// FIXME posledni OR je nove pridany - tezko rict, jak se to v praxi chova
			// Kdyz ma device jeste vychozi ID a nebo neznam jeho interface, poslu to na broadcast
			if ((dest_short_id == SHORT_ID_DEV_DEF) || ((itf != ITF_NRF) && (itf != ITF_RS485)) || (((activity_cntr % 2) == 0) && (state == DEV_STATE_ALIVE))){
				plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_BROADCAST_DEF;
				dest_short_id = SHORT_ID_BROADCAST;		//SHORT_ID_DEV_DEF;
				need_ack = false;

				PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] (activity_cntr % 2) == 0: -> FAKE BROADCAST\n", print_itf());
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] ENUM_PCKT_TYPE_BROADCAST_DEF\n", print_itf());
			} else {

				plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_UNICAST;
				need_ack = true;
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] ENUM_PCKT_TYPE_UNICAST\n", print_itf());
			}
		}
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] device_index=%d, short_id=0x%02X\n", print_itf(), device_index, dest_short_id, plus_all.transaction_enum.item.type);


		// Podle parametru rozhoduju, o jaky typ enuemrace pujde.
		/*if((type == ENUM_PCKT_TYPE_BROADCAST_BRUTE)){	// || (dest_short_id == SHORT_ID_BROADCAST) ){
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_BROADCAST_BRUTE;	// Nekontroluju full id u prijemce, nemusim ted nic poslat.
			need_ack = false;
			PROT_PLUS_ENUM("[PLUS][ENUM] device_index=0x%02X, BROADCAST_BRUTE\n", device_index, temp_enum_pckt.item.type);

		}else if((dest_short_id == SHORT_ID_DEV_DEF) ){		// type == ENUM_PCKT_TYPE_BROADCAST_SOFT){
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_BROADCAST_SOFT;	// Nekontroluju full id u prijemce, nemusim ted nic poslat.
			need_ack = false;
			PROT_PLUS_ENUM("[PLUS][ENUM] device_index=0x%02X, BROADCAST_SOFT\n", device_index, temp_enum_pckt.item.type);
		}else if(type == ENUM_PCKT_TYPE_UNICAST){
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_UNICAST;
			need_ack = true;
			PROT_PLUS_ENUM("[PLUS][ENUM] device_index=0x%02X, UNICAST (%d)\n", device_index, temp_enum_pckt.item.type);
		}*/
#if PROT_PLUS_BIN_ENABLE
		sprintf((char*) temp_enum_pckt.item.dev_full_id, "CHCI_ZNOVA_ENUMEROVAT");	// Debug text.
#endif

		// Pro unicast a default_broadcast najdu full id + short_id, s kterym pracuji a pribalim ho do zpravy.
		if((plus_all.transaction_enum.item.type == ENUM_PCKT_TYPE_UNICAST) || (plus_all.transaction_enum.item.type == ENUM_PCKT_TYPE_BROADCAST_DEF)){
			if (DevList::get_full_id_at_index(&full_id, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] full se NEPODARILo zjistit!!!\n\n", print_itf());
				//plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 47\n", print_itf());
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 2\n", print_itf());
				return 2;
			}else{
				memcpy(plus_all.transaction_enum.item.full_id, full_id, FULL_ID_LENGTH + 1);		// Vykopiruju vcetne terminacni nuly.
				plus_all.transaction_enum.item.full_id[FULL_ID_LENGTH] = '\0';
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] full = %s\n", print_itf(), (char *)plus_all.transaction_enum.item.full_id);
			}
		}/*else{
			// Kdyz je adresa SHORT_ID_DEV_DEF, nevim kam to poslat. Poslu na broadcast.
			dest_short_id = SHORT_ID_BROADCAST;
		}*/

		plus_all.transaction_enum.item.short_id = 0;	// Dummy data - polozka uzitecna az v samotnem procesu enumerace.
		plus_all.transaction_enum.item.step 	= 0;	// Dummy data - polozka uzitecna az v samotnem procesu enumerace.


		// Vyplnim HLAVICKU PLUS vrstvy.
		plus_all.transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
		plus_all.transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
		plus_all.transaction_enum.item.head.item.bCRC = 0x51;	// todo doplnit crc

		// Pro unicast zjistim, na jakem interface zarizeni bezi.
		/*if(temp_enum_pckt.item.type == ENUM_PCKT_TYPE_UNICAST){
			// Pro bezdraty posilam vzdy na vychozi adresu (slozena enuemrace)
			if (DevList::get_state(&dev_state, dest_short_id) != DEVLIST_OK){
				PROT_PLUS_ENUM("[PLUS][ENUM] dev_state se NEPODARILo zjistit!!!\n\n");
				return 4;
			}
		}*/

		// Pro unicast zjistim, na jakem interface zarizeni bezi.
		if (DevList::get_state_at_index(&dev_state, device_index) != DEVLIST_OK){
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] dev_state se NEPODARILo zjistit!!!\n\n", print_itf());
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 3\n", print_itf());
			return 4;
		}

		DevList::print_state_list(dev_state, pole);
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] short_id=0x%02X, state=%s, %s\n", print_itf(), dest_short_id, pole, plus_all.transaction_enum.item.type == ENUM_PCKT_TYPE_UNICAST ? "UNICAST" : "BROADCAST_xxx");

		DevList::unlock();
		PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 4\n", print_itf());

		// Necham to odeslat nizsimi vrstvami.
		if(plus_scheduler_add(plus_all.transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, dest_short_id, false, need_ack) < 0){
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
			return 12;
		}


#endif
		return 0;
	}

	/**
	 *
	 */
	void plus_enum_callback_rx_finished(EnumTransactionStructTypeDef * incomming_data){
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] Enum Rx finished\n", print_itf());
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] full_id=%s, shor_id=%d, step=%d, type=%d\n", print_itf(), incomming_data->item.full_id, (uint32_t) incomming_data->item.short_id,  incomming_data->item.step,  incomming_data->item.type);


		switch(incomming_data->item.type){
			case ENUM_PCKT_TYPE_EN:
			case ENUM_PCKT_TYPE_DIS:
				plus_enum_process(incomming_data);	// Enuemrace po spusteni device (Yoda + Device).
				break;
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
			case ENUM_PCKT_TYPE_BROADCAST_BRUTE:
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] ****** ENUM_PCKT_TYPE_REPEAT_BROADCAST_BRUTE ******\n\n", print_itf());
				plus_enum.state = ENUM_STATE_STARTUP;						// Odstartuju novou enumeraci.
				plus_all.state = PLUS_STATE_READY;							// FIXME pridano kvuli uvaznuti 05012017
				PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 40\n", print_itf());
				_bus->get_base()->set_my_short_id(SHORT_ID_DEV_DEF);	// Nastavim vychozi adresu radeji rovnou zde.
				break;

			case ENUM_PCKT_TYPE_BROADCAST_SOFT:
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] ****** ENUM_PCKT_TYPE_REPEAT_BROADCAST_SOFT ******\n\n", print_itf());
				PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] my_state=%d, my_id=0x%02X\n", print_itf(), _bus->get_base()->get_my_state(), _bus->get_base()->get_my_short_id());

				if((_bus->get_base()->get_my_state() != DEV_STATE_ENUMERATED) && (_bus->get_base()->get_my_state() != DEV_STATE_DISCONNECTED)){
					PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] restart enumerace\n", print_itf());
					plus_enum.state = ENUM_STATE_STARTUP;						// Odstartuju novou enumeraci.
					plus_all.state = PLUS_STATE_READY;							// FIXME pridano kvuli uvaznuti 05012017
					PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 41\n", print_itf());
					_bus->get_base()->set_my_short_id(SHORT_ID_DEV_DEF);	// Nastavim vychozi adresu radeji rovnou zde.
				}else{
					PROT_PLUS_ENUM_TRACE("[PLUS][%s][ENUM] Neni enuemrace pro me.\n", print_itf());
					plus_all.state = PLUS_STATE_READY;							// FIXME pridano 26012017
					PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 42\n", print_itf());
				}
				break;

			case ENUM_PCKT_TYPE_UNICAST:
			case ENUM_PCKT_TYPE_BROADCAST_DEF:
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] ****** ENUM_PCKT_TYPE_REPEAT_UNICAST ******\n\n", print_itf());
				char pole[30];
				get_full_id((char *) pole);

				if(strncmp(pole, (char *)incomming_data->item.full_id, FULL_ID_LENGTH) == 0){
					PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] Full ID je moje\n", print_itf());
					plus_enum.state = ENUM_STATE_STARTUP;						// Odstartuju novou enumeraci.
					plus_all.state = PLUS_STATE_READY;							// FIXME pridano kvuli uvaznuti 05012017
					PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 43\n", print_itf());
					_bus->get_base()->set_my_short_id(SHORT_ID_DEV_DEF);	// Nastavim vychozi adresu radeji rovnou zde.
				}else{
					plus_all.state = PLUS_STATE_READY;							// FIXME pridano 26012017
					PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 44\n", print_itf());
					PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM] Neni enuemrace pro me ", print_itf());
					PROT_PLUS_ENUM_DEBUG("my_full=%s, ", pole);
					PROT_PLUS_ENUM_DEBUG("get_full=%s\n",(char *)incomming_data->item.full_id);
				}
				break;
#endif
			default:
				plus_all.state = PLUS_STATE_READY;							// FIXME pridano 26012017
				PROT_PLUS_TRACE("[PLUS][%s] >>> Ready 45\n", print_itf());
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] ERROR - unknown type: %d\n\n\n", print_itf(), incomming_data->item.type);
		}
	}


	/**
	 *
	 */
	void plus_enum_callback_tx_finished(EnumTransactionStructTypeDef * var){
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Enum Tx finished\n", print_itf());
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] var->item.step=%d, var->item.type=%d\n", print_itf(), var->item.step, var->item.type);

#if defined(TARGET_BYZANCE_YODAG2)
		if(var->item.step == ID_EXCHANGE_STEP_4){
			PROT_PLUS_ENUM_INFO("[PLUS][%s] Volam callback new_device_found: %s\n", print_itf(), (char *) plus_enum.full_id);

			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] DevList::lock() failed\n", print_itf());
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 23 B\n", print_itf());
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 2\n", print_itf());
			DevList::set_state(var->item.short_id, DEV_STATE_ENUMERATED);				// Aktualizovat stav zarizeni.
			DevList::set_activity_cntr((char *) plus_enum.full_id, 0);
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 5\n", print_itf());

			if(_sender_callback_new_device_found){
				_sender_callback_new_device_found.call((char *)plus_enum.full_id);
			}
			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 23 A\n", print_itf());

		// Zakazana enuemrace
		} else if((var->item.step == ID_EXCHANGE_STEP_2) && (plus_enum.state == ENUM_STATE_FINISHED)){
			PROT_PLUS_ENUM_INFO("[YODA][%s] >>> ENUMERACE ZAKAZANA - tx finished callback\n", print_itf());

			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] DevList::lock() failed\n", print_itf());
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 24 B\n", print_itf());
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 3\n", print_itf());
			DevList::set_state(var->item.short_id, DEV_STATE_DISCONNECTED);
			DevList::set_activity_cntr((char *) plus_enum.full_id, 0);
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 6\n", print_itf());

			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 24 A\n", print_itf());
		// Yoda odeslal jsem prikaz pro opakovanou enumeraci. Prikaz odeslan, zde zpracovani:
		} else if(var->item.type == ENUM_PCKT_TYPE_UNICAST){
			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 25 A\n", print_itf());
		} else if(var->item.type == ENUM_PCKT_TYPE_BROADCAST_DEF){
			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 25 B\n", print_itf());
		} else if((var->item.type == ENUM_PCKT_TYPE_BROADCAST_SOFT)){
			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 26 A\n", print_itf());
		} else if((var->item.type == ENUM_PCKT_TYPE_BROADCAST_BRUTE)){
			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 26 B\n", print_itf());
		}
#endif
	}



	void plus_enum_callback_tx_failed(void){
		PROT_PLUS_ENUM_ERROR("[PLUS][%s] Enum Tx Failed\n", print_itf());
#if defined(TARGET_BYZANCE_YODAG2)
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Pred callbackem\n", print_itf());
		if(_sender_callback_enum_tx_failed){
			_sender_callback_enum_tx_failed.call();
		}

		// U Yody znamena nepovedena enumerace, ze ukoncim aktivitu vrstvy a cekam na dalsi udalosti.
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 20 C\n", print_itf());
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Enumerace se nepovedla a korektne ukoncim jeden pokus.
		// Zavolam fci pro zrusim enumeracni pokusu a pripraveni se na novy.
		// Fce enum_state_machine() se o dalsi pokus postara sama.

		// Hodim se do stavu ready, abych nic neblokoval.
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 20 B\n", print_itf());

		plus_enum_process_failed_operation();
#endif
	}




/**
 * Funkce volana callbackem plus_enum_callback_rx_finished pro zpracovani dorucenych dat enumerace (= vlastni proces enumerace).
 */
void plus_enum_process(EnumTransactionStructTypeDef * incomming_data){
	//EnumTransactionStructTypeDef		temp_enum_pckt;
	switch(incomming_data->item.step){
#if defined(TARGET_BYZANCE_YODAG2)
		// Vykonava YODA: device mu poslal 1. zpravu se svym full ID
		case ID_EXCHANGE_STEP_1:
			PROT_PLUS_ENUM_INFO("\n[PLUS][%s][ENUM] ID_EXCHANGE_STEP_1\n", print_itf());

			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] DevList::lock() failed\n", print_itf());
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 27 B\n", print_itf());
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 4\n", print_itf());
			DevList::add_device(&(plus_enum.short_id), (char *) incomming_data->item.full_id, false);	// Pridam Device do listu, ulozim jeho short id do prac. struktury.
			DevList::set_itf((char *) incomming_data->item.full_id, _my_itf);						// Ulozit interface, kde zarizeni komunikuje.
			DevList::set_state((char *) incomming_data->item.full_id, DEV_STATE_ALIVE);				// Aktualizovat stav zarizeni.
			memcpy(plus_enum.full_id, incomming_data->item.full_id, FULL_ID_LENGTH + 1);	// Ulozim si do prac. struktuy jeste full ID
			PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM][YODA] Device full ID=%s, short ID=0x%02X, %s\n", print_itf(), (char *)plus_enum.full_id, (int16_t)plus_enum.short_id, _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));

			// jistim, jestli ma Device saved status.
			bool temp_saved;
			if(DevList::is_saved(&temp_saved, (char *) incomming_data->item.full_id) != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][YODA] Chyba pri vycitani save statusu, Device full ID=%s.\n", print_itf(), (char *)incomming_data->item.full_id);
				plus_enum.state = ENUM_STATE_FINISHED;
				plus_all.state = PLUS_STATE_READY;
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 7 A\n", print_itf());
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 27 A\n", print_itf());
				return;
			}
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 7 B\n", print_itf());

			// Device neni saved, nebudu delat celou enumeraci.
			if(temp_saved == false){
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM][YODA] Enumerace budu zakazovat, Device full ID=%s.\n", print_itf(), (char *)plus_enum.full_id);
				plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_DIS;		// Enumeraci chci zakazat.
				plus_enum.state = ENUM_STATE_FINISHED;
				//plus_state = PLUS_STATE_READY;	// Tady ne, transakce konci az po TX_finished callbacku
			}else {
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM][YODA]  Enumerace povolena. Device full ID=%s, short ID=0x%0X, %s\n", print_itf(), (char *) plus_enum.full_id, (int16_t)plus_enum.short_id, _my_itf == ITF_RS485 ? "ITF_RS485" : ( _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));
				plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_EN;		// Enumerace povolena.
				plus_enum.state = ENUM_STATE_PROGRESS;
			}


			// Pripravim si pckt pro odeslani zpatky
			memcpy(plus_all.transaction_enum.item.full_id, plus_enum.full_id, FULL_ID_LENGTH + 1);	// Nakopiruju Full ID
			plus_all.transaction_enum.item.step = ID_EXCHANGE_STEP_2;		// Jde o DRUHY krok enumerace.
			plus_all.transaction_enum.item.short_id = plus_enum.short_id;	// Zapisu prirazeno short id
			plus_all.transaction_enum.item.yoda_hash = get_chip_hash();	// Poslu hash Yody do device.

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			plus_all.transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			plus_all.transaction_enum.item.head.item.bCRC = 0x52;	// todo doplnit crc

			// Odeslu to do Device zpatky.
			if(plus_scheduler_add(plus_all.transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, incomming_data->item.short_id, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
				break;
			}

			PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_enum_process - FINISHED OK\n", print_itf());
			break;
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Vykonava Device: Yoda mu poslal full + short ID.
		case ID_EXCHANGE_STEP_2:
			PROT_PLUS_ENUM_INFO("\n[PLUS][ENUM] ID_EXCHANGE_STEP_2\n", print_itf());
			char pole[30];

			get_full_id(pole);			// Ziskam svoje full ID.

			// Pokud se Full ID lisi, je to chyba.
			if(strncmp((char *) incomming_data->item.full_id, pole, FULL_ID_LENGTH + 1) != 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] Nesedi overovane full ID, zahazuju data.\n", print_itf());
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] get=%s, expect=%s\n", print_itf(), incomming_data->item.full_id, pole);
				plus_enum.state = ENUM_STATE_FAILED;
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 28\n", print_itf());
				return;
			}

			// Zmenim si adresu at budu nebo nebude enumerovany.
			_bus->get_base()->set_my_short_id(incomming_data->item.short_id);

			// Byla enumerace zakazana?
			if(incomming_data->item.type == ENUM_PCKT_TYPE_DIS){
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM][DEV]    >>> ENUMERACE ZAKAZANA. UKONCENO (my_short_id=0x%02X).\n", print_itf(), _bus->get_base()->get_my_short_id());
				_bus->get_base()->set_my_state(DEV_STATE_DISCONNECTED);

#if defined(TARGET_BYZANCE_WRLSKITG2)
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM][DEV]    >>> Prechod na RADIO_NRF_ADDRESS_SERVICE\n", print_itf());
				plus_enum.radio_back_bool = true;
				plus_enum.radio_back_time = plus_all.timer.read_ms();
#endif

				plus_enum.state = ENUM_STATE_DISABLED;	// Jsem zakazany Device (ale short ID si necham pridelene)
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 29\n", print_itf());
				return;
			}

			// Uz jsem v minulosti has dostal a je jiny nez ten, co ted prisel?
			if((_bus->get_base()->get_yoda_hash() != 0) && (_bus->get_base()->get_yoda_hash() != incomming_data->item.yoda_hash)){
				PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM][DEV]    >>> ENUMERACE ZAKAZANA - neplatny hash (my=0x%08X, received=0x%08X)\n", print_itf(), _bus->get_base()->get_yoda_hash(), incomming_data->item.yoda_hash);
				return;		// Koncim, ptz nechci byt preenumerovan jinym Yodou.
			}

			// Enumerace povolena, ulozim si hash Yody, ktery me enumeroval.
			_bus->get_base()->set_yoda_hash(incomming_data->item.yoda_hash);


			// Pripravim data k odeslani - enumerace povolena.
			strncpy((char *)plus_all.transaction_enum.item.full_id, (char *)incomming_data->item.full_id, FULL_ID_LENGTH + 1);
			plus_all.transaction_enum.item.short_id = incomming_data->item.short_id;
			plus_all.transaction_enum.item.step = ID_EXCHANGE_STEP_3;
			plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_EN;

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			plus_all.transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			plus_all.transaction_enum.item.head.item.bCRC = 0x53;	// todo doplnit crc

			// Odeslu to do Yody zpatky.
			if(plus_scheduler_add(plus_all.transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, SHORT_ID_YODA, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
				break;
			}
			break;
#endif


#if defined(TARGET_BYZANCE_YODAG2)
		// Vykonava YODA: Device poslal do Yody full + short ID na kontrolu.
		case ID_EXCHANGE_STEP_3:
			PROT_PLUS_ENUM_INFO("\n[PLUS][%s][ENUM] ID_EXCHANGE_STEP_3\n", print_itf());

			// Pokud se Full ID lisi, je to chyba.
			if(strncmp((char *) incomming_data->item.full_id, (char *) plus_enum.full_id, FULL_ID_LENGTH) != 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] Nesedi overovane full ID, zahazuju data.\n", print_itf());
				PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][DEV] get=%s, expect=%s\n", print_itf(), incomming_data->item.full_id, plus_enum.full_id);
				plus_enum.state = ENUM_STATE_FINISHED;
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 30\n", print_itf());
				return;
			}

			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][ENUM][YODA] Yoda zpetne prijal full + short ID=0x%0X.\n", print_itf(), (int16_t)incomming_data->item.short_id);


			// Pripravim si pckt pro odeslani zpatky
			memcpy(plus_all.transaction_enum.item.full_id, plus_enum.full_id, FULL_ID_LENGTH + 1);	// Nakopiruju Full ID
			plus_all.transaction_enum.item.step = ID_EXCHANGE_STEP_4;		// Jde o DRUHY krok enumerace.
			plus_all.transaction_enum.item.short_id = plus_enum.short_id;	// Zapisu prirazeno short id
			plus_all.transaction_enum.item.type = ENUM_PCKT_TYPE_EN;

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			plus_all.transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			plus_all.transaction_enum.item.head.item.bCRC = 0x54;	// todo doplnit crc

			// Odeslu to do Device zpatky.
			if(plus_scheduler_add(plus_all.transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, incomming_data->item.short_id, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
				break;
			}
			break;
#endif


#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Vykonava Device: Yoda mu poslal ukoncovaci zpravu.
		case ID_EXCHANGE_STEP_4:
			PROT_PLUS_ENUM_INFO("\n[PLUS][%s][ENUM] ID_EXCHANGE_STEP_4\n", print_itf());
			get_full_id(pole);			// Ziskam svoje full ID.

			// Pokud se Full ID lisi, je to chyba.
			if(strncmp((char *) incomming_data->item.full_id, pole, FULL_ID_LENGTH) != 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] STEP_4: Nesedi overovane full ID, zahazuju data.\n", print_itf());
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] STEP_4: get=%s, expect=%s\n", print_itf(), incomming_data->item.full_id, pole);
				plus_enum.state = ENUM_STATE_FAILED;
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 31\n", print_itf());
				return;
			}

			if(incomming_data->item.short_id != _bus->get_base()->get_my_short_id()){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] STEP_4: Nesedi overovane short ID.\n", print_itf());
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM][DEV] STEP_4: get=0x%03X, expect=0x%03X\n", print_itf(), incomming_data->item.short_id, _bus->get_base()->get_my_short_id());
				plus_enum.state = ENUM_STATE_FAILED;
				plus_all.state = PLUS_STATE_READY;
				PROT_PLUS_TRACE("[PLUS][%s] >>> READY 32\n", print_itf());
				return;
			}

			PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM]xxxxxxxxxxxxxxxxxxxxxxxxx\n", print_itf());
			PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] Exchange ID FINISHED, DEVICE NEW SHORT ID=0x%03X\n", print_itf(),  _bus->get_base()->get_my_short_id());
			PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM] YODA_HASH=0x%08X\n", print_itf(), _bus->get_base()->get_yoda_hash());
			PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM]    >>> ENUEMRACE USPESNE UKONCENA.\n", print_itf());
			PROT_PLUS_ENUM_INFO("[PLUS][%s][ENUM]xxxxxxxxxxxxxxxxxxxxxxxxx\n", print_itf());

			_bus->get_base()->set_my_state(DEV_STATE_ENUMERATED);
			if(_sender_callback_connection_change){
				_sender_callback_connection_change.call(_bus->get_base()->get_my_short_id());
			}
			plus_enum.state = ENUM_STATE_FINISHED;
			plus_all.state = PLUS_STATE_READY;
			PROT_PLUS_TRACE("[PLUS][%s] >>> READY 33\n", print_itf());
			break;
#endif
		default:
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] ERROR - unknown step\n\n", print_itf());
			break;
		}
	}





	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Prenos binarky
	// ###
	// ###################################################################################################
	// ###################################################################################################
	uint16_t bin_block_cnt(uint32_t bin_len){
		uint16_t pom = bin_len/PROT_PLUS_BIN_BLOCK_LEN;
		if(bin_len !=  pom * PROT_PLUS_BIN_BLOCK_LEN){
			pom++;
		}
		return pom;
	}


	inline void bin_state_machine(void){
#if defined(TARGET_BYZANCE_YODAG2)
		if(plus_bin.state == BIN_STATE_NONE){
			return;
		}

		if(plus_bin.state == BIN_STATE_START){
			plus_bin.state = BIN_STATE_ERASE;
			plus_bin.timeout = plus_all.timer.read_ms();
			plus_bin.y.erase_time = plus_bin.timeout;
			plus_bin.y.wait_for_base = false;
			plus_bin.block_cntr = 0;			// Odesilam od prvniho bloku.
			plus_bin.y.block_err_cntr = 0;		// Zacinam presnos snula chybami.
			plus_bin.y.block_size = PROT_PLUS_BIN_BLOCK_LEN;
		}


		// Kontrola timeoutu (zaseknuti procesu)
		/*if((plus_bin.state == BIN_STATE_ERASE) || (plus_bin.state == BIN_STATE_PROGRESS) || (plus_bin.state == BIN_STATE_LAST)){
			// Kontrola vyprseni timeoutu (zaseknuti prenosu) na strane Yoda.
			if(timeout_expired(plus_all.timer.read_ms(), plus_bin.timeout, 5000)){
				PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] timeout\n", print_itf());
				plus_bin_callback_tx_failed();		// Neukoncim to cele, ale zopakuju dalsi pokus.
			}
		}*/


		if(plus_bin.state == BIN_STATE_ERASE){
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] BIN_STATE_ERASE\n", print_itf());
			Thread::wait(10);

			if((timeout_expired(plus_all.timer.read_ms(), plus_bin.y.erase_time, 300))){
				plus_bin.y.erase_time = plus_all.timer.read_ms();

				plus_all.transaction_bin.item.cntr  = 0;
				plus_all.transaction_bin.item.len   = plus_bin.y.len;
				plus_all.transaction_bin.item.type  = plus_bin.y.type;
				plus_all.transaction_bin.item.phase = BIN_PHASE_ERASE;

				// Vyplnim HLAVICKU PLUS vrstvy.
				plus_all.transaction_bin.item.head.item.bType = PLUS_TYPE_BIN;
				plus_all.transaction_bin.item.head.item.bLen = sizeof(BinTransactionStructTypeDef) - PROT_PLUS_BIN_BLOCK_LEN ;	// Poslu vsechno, jen datovou cas vynecham (je prazdna)
				plus_all.transaction_bin.item.head.item.bCRC = 0x11;	// todo doplnit crc

				// Naplnim transfer strukturu
				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] item.len=%d, head.item.bLen=%d\n", print_itf(), plus_all.transaction_bin.item.len, plus_all.transaction_bin.item.head.item.bLen);



				// Odeslu to ven z Yody
				if(plus_scheduler_add(plus_all.transaction_bin.all, plus_all.transaction_bin.item.head.item.bLen, PLUS_TYPE_BIN, plus_bin.y.send_short_id, true, true) < 0){
					PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
					return;
				}
			}


		}


		if(plus_bin.state == BIN_STATE_PROGRESS){
			// Odeslal jsem balicek binarky a cekam az mi BASE vrstva rekne, ze byl dorucen.
			if(plus_bin.y.wait_for_base){
				return;	// Prozatim cekam.
			}
			plus_bin.y.wait_for_base = true;

			if(plus_bin.y.block_err_cntr > PROT_PLUS_BIN_REPEAT){
				binary_transfer_tx_failed();
				return;
			}

			uint32_t bin_offset = plus_bin.y.block_size * plus_bin.block_cntr;

			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] offset=%d, cntr=%d\n", print_itf(), bin_offset, plus_bin.block_cntr);

			// Nactu blok binarky z externi flashky
			_ext_mem->read_data(EXTPART_BUFFER, bin_offset, plus_all.transaction_bin.item.data, plus_bin.y.block_size);

			plus_all.transaction_bin.item.cntr  = plus_bin.block_cntr;
			plus_all.transaction_bin.item.len   = plus_bin.y.len;
			plus_all.transaction_bin.item.type  = plus_bin.y.type;
			plus_all.transaction_bin.item.phase = BIN_PHASE_UPLOAD;

			// Vyplnim HLAVICKU PLUS vrstvy.
			plus_all.transaction_bin.item.head.item.bType = PLUS_TYPE_BIN;
			plus_all.transaction_bin.item.head.item.bLen = sizeof(BinTransactionStructTypeDef);	// Delka = cista data + overhead plus vrstvy
			plus_all.transaction_bin.item.head.item.bCRC = 0x11;	// todo doplnit crc

			// Naplnim transfer strukturu
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] YYY: item.len=%d, head.item.bLen=%d\n", print_itf(), plus_all.transaction_bin.item.len, plus_all.transaction_bin.item.head.item.bLen);

			// Odeslu to ven z Yody
			if(plus_scheduler_add(plus_all.transaction_bin.all, plus_all.transaction_bin.item.head.item.bLen, PLUS_TYPE_BIN, plus_bin.y.send_short_id, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][ENUM] plus_add_sending_front FAILED\n", print_itf());
				return;
			}

			// Pokud je to posledni blok, ukoncim prenos.
			if((plus_bin.block_cntr + 1) == bin_block_cnt(plus_bin.y.len)){
				PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Odesilam psoeldni blok binarky\n", print_itf());
				plus_bin.state = BIN_STATE_LAST;
			}
		}
#endif


#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		if(plus_bin.state == BIN_STATE_ERASE){
			PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] bin_state_machine BIN_STATE_ERASE\n", print_itf());
			plus_bin.timeout = plus_all.timer.read_ms();

			uint32_t erase_start = INTPART_BACKUP + plus_bin.d.page_erased * ADDR_FLASH_DEVICE_PAGE_SIZE;
			plus_bin.d.page_erased++;
			uint32_t erase_end = INTPART_BACKUP + plus_bin.d.page_erased * ADDR_FLASH_DEVICE_PAGE_SIZE;

			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] erase_start/end 0x%08X/0x%08X (pages %d/%d)\n", print_itf(), erase_start, erase_end, plus_bin.d.page_erased, INTMEM_SIZEOF_BACKUP/ADDR_FLASH_DEVICE_PAGE_SIZE);


			if(plus_bin.d.page_erased < INTMEM_SIZEOF_BACKUP/ADDR_FLASH_DEVICE_PAGE_SIZE){
				uint8_t ret = _int_mem->erase(erase_start, erase_end);

				_wd->service();
				if(ret != 0){
					PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] _int_mem->erase() error=%d\n", ret);
					PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] erase_start/end 0x%08X/0x%08X (pages %d/%d)\n", print_itf(), erase_start, erase_end, plus_bin.d.page_erased, INTMEM_SIZEOF_BACKUP/ADDR_FLASH_DEVICE_PAGE_SIZE);
					Thread::wait(10);
				}



			/*	PROT_PLUS_BIN_ERROR("********************************************\n");
				PROT_PLUS_BIN_ERROR("thread SENDER\n");
				PROT_PLUS_BIN_ERROR("stack size = %d\n",  Thread::stack_size());
				PROT_PLUS_BIN_ERROR("free stack = %d\n", Thread::free_stack());
				PROT_PLUS_BIN_ERROR("used stack = %d\n", Thread::used_stack());
				PROT_PLUS_BIN_ERROR("max stack = %d\n", Thread::max_stack());
				PROT_PLUS_BIN_ERROR("********************************************\n");*/


			}else{
				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] BIN_STATE_ERASE -> BIN_STATE_FLASH_CLEANED\n", print_itf());
				plus_bin.state = BIN_STATE_FLASH_CLEANED;
			}

		}
#endif


		// Kontrola vyprseni timeoutu (zaseknuti prenosu) na strane Device.
		if((plus_bin.state == BIN_STATE_ERASE) || (plus_bin.state == BIN_STATE_PROGRESS) || (plus_bin.state == BIN_STATE_LAST)){
				if(timeout_expired(plus_all.timer.read_ms(), plus_bin.timeout, 5000)){
				PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] timeout\n", print_itf());
				#if defined(TARGET_BYZANCE_YODAG2)
					plus_bin_callback_tx_failed();		// Konec VYSILANI. Neukoncim to cele, ale zopakuju dalsi pokus.
				#endif
				#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
					binary_transfer_rx_failed();		// Konec PRIJMU.
				#endif
			}
		}

	}


	/**
	 * Dokonceni vysilani jedne transakce z prenosu binarky (tj. prenos jednoho balicku binarky se dokoncil).
	 */
	void plus_bin_callback_tx_finished(BinTransactionStructTypeDef * outcomming_data){
		PROT_PLUS_BIN_TRACE("[PLUS][%s] plus_bin_callback_tx_finished entered\n", print_itf());
#if defined(TARGET_BYZANCE_YODAG2)
		// Do Yody prislo potvrzeni na posledni odeslany balik dat binarky.
		if(plus_bin.state == BIN_STATE_LAST){
			PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] bin_state == BIN_STATE_LAST\n", print_itf());
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] bin_state_procenta = true;\n", print_itf());
			Thread::wait(25);	// 1302217: wait() 200 ok, 25 ok, 5 ok

			plus_bin.state_procenta = true;
			plus_bin.state = BIN_STATE_NONE;
			plus_all.state = PLUS_STATE_READY;

		// Dokoncil se jiny nez posledni balicek prenosu binarky, pokracuju s dalsim balickem.
		}else if(plus_bin.state == BIN_STATE_PROGRESS){
			PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] bin_state == BIN_STATE_LAST\n", print_itf());
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] Send package %d, next %d\n", print_itf(), plus_bin.block_cntr, plus_bin.block_cntr + 1);
			plus_bin.block_cntr++;							// Prejdi na dalsi balicek.
			plus_bin.y.block_err_cntr = 0;					// Smazu si pocitadlo chyb - pocitam individualne pro kazdy balicek zvlast.
			plus_bin.y.wait_for_base = false;				// Base vrstva dokoncila prenos balicku, PLUSko muze zacit s dalsim balickem.
			plus_bin.timeout = plus_all. timer.read_ms();	// Aktualizuju si timeout.
		}
#endif
	}



	/**
	 * Dokonceni prijmu jedne transakce z prenosu binarky (tj. prenos jednoho balicku binarky se dokoncil).
	 */
	void plus_bin_callback_rx_finished(BinTransactionStructTypeDef * bin_struct){
#if defined(TARGET_BYZANCE_YODAG2)
		if((plus_bin.state == BIN_STATE_ERASE) && (bin_struct->item.phase == BIN_PHASE_CLEANED)){
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] BIN_STATE_ERASE -> BIN_STATE_PROGRESS\n", print_itf());
			plus_bin.state = BIN_STATE_PROGRESS;
			plus_bin.timeout = plus_all.timer.read_ms();
		}
#endif


#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		uint32_t arrived_data_len = PROT_PLUS_BIN_BLOCK_LEN;	// Zajima me velikost jen dat. casti, ne cele bin transakce vcetne hlavicky. // rx_data->item.bLen;



		// Podle faze procesu prenosu bianrky delam ruzne veci
		switch(bin_struct->item.phase){
			case BIN_PHASE_ERASE:
				PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] BIN_PHASE_ERASE.\n", print_itf());

				// Kdyz NEzpracovavam vymazavani pameti, zacnu.
				if(plus_bin.state != BIN_STATE_ERASE){
					PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] -> BIN_STATE_ERASE\n", print_itf());
					plus_bin.state = BIN_STATE_ERASE;
					plus_bin.d.page_erased = 0;
					break;
				}

				// Kdyz zpracovavam vymazavani pameti, odpodam takto.
				if(plus_bin.state == BIN_STATE_ERASE){
					__NOP();
				}

				// Mazani pameti ukonceno
				if(plus_bin.state == BIN_STATE_FLASH_CLEANED){
					PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] BIN_STATE_FLASH_CLEANED\n", print_itf());
					plus_all.transaction_bin.item.cntr  = 0;
					plus_all.transaction_bin.item.len   = 0;
					plus_all.transaction_bin.item.type  = 0;
					plus_all.transaction_bin.item.phase = BIN_PHASE_CLEANED;

					// Vyplnim HLAVICKU PLUS vrstvy.
					plus_all.transaction_bin.item.head.item.bType = PLUS_TYPE_BIN;
					plus_all.transaction_bin.item.head.item.bLen = sizeof(BinTransactionStructTypeDef) - PROT_PLUS_BIN_BLOCK_LEN ;	// Poslu vsechno, jen datovou cas vynecham (je prazdna)
					plus_all.transaction_bin.item.head.item.bCRC = 0x11;	// todo doplnit crc

					// Odeslu to ven z Yody
					if(plus_scheduler_add(plus_all.transaction_bin.all, plus_all.transaction_bin.item.head.item.bLen, PLUS_TYPE_BIN, SHORT_ID_YODA, true, true) < 0){
						PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] plus_add_sending_front FAILED\n", print_itf());
						break;
					}
					break;
				}
				break;

			case BIN_PHASE_UPLOAD:
				// Zacinam prenos binarky, toto je prijem PRVNIHO baliku dat.
				if(bin_struct->item.cntr == 0){
					plus_bin.state = BIN_STATE_PROGRESS;
					plus_all.state = PLUS_STATE_BUSY_RX;
					PROT_PLUS_TRACE("[PLUS][%s] >>> RX 34\n", print_itf());
					plus_bin.d.offset = 0;
					plus_bin.block_cntr = -1;

					/*int32_t pom = plus_all.timer.read_ms();
					PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] Prvni balicek binarky. Chystam se mazat flashku time=%d.\n", print_itf(), pom);
					 _int_mem->erase(INTPART_BACKUP, INTPART_BACKUP + INTMEM_SIZEOF_BACKUP);
					 PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] Flashka smazana, time=%d.\n\n", print_itf(), plus_all.timer.read_ms() - pom);

					pom = plus_all.timer.read_ms()
					PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] write(false) - time=%d.\n", print_itf(), pom);
					_int_mem->write_data(INTPART_BACKUP, plus_bin.d.offset, bin_struct->item.data, arrived_data_len, false);
					PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] write(false), konec - time=%d.\n\n", print_itf(), plus_all.timer.read_ms() - pom);

					pom = plus_all.timer.read_ms()
					PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] write(true) - time=%d.\n", print_itf(), pom);
					_int_mem->write_data(INTPART_BACKUP, plus_bin.d.offset, bin_struct->item.data, arrived_data_len, true);
					PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] write(true), konec - time=%d.\n\n", print_itf(), plus_all.timer.read_ms() - pom);
					*/

				// Prenos prvniho baliku to neni, tzn prenos binarky uz musel zacit drive a pokud
				// nejsem ve stavu BIN_STATE_PROGRESS, pak baliky s jinym cislem neprijmu.
				}else if(plus_bin.state != BIN_STATE_PROGRESS){
					PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Not in progress (state=%d, cntr=%d).", print_itf(), plus_bin.state, bin_struct->item.cntr);
					return;
				}
				//PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] offset=%d, rewrite=%d, dala_len=%d/%d (pure data now/all), cntr=%d/%d (pckt/loc), type=%d\n", print_itf(), plus_bin.d.offset, plus_bin.d.page_rewrite, arrived_data_len, bin_struct->item.len, bin_struct->item.cntr, plus_bin.block_cntr, bin_struct->item.type);

				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] offset=%d, type=%d\n", print_itf(), plus_bin.d.offset, bin_struct->item.type);
				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] item.len=%d, head.item.bLen=%d \n", print_itf(), bin_struct->item.len, bin_struct->item.head.item.bLen);



				// Kontrola cisla baliku dat, poznamenani si noveho.
				if(bin_struct->item.cntr == plus_bin.block_cntr + 1){
					plus_bin.block_cntr = bin_struct->item.cntr;
				}else{
					PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Nesedi cislo baliku dat (%d!=dd)\n.", print_itf(), bin_struct->item.cntr, plus_bin.block_cntr + 1);
					return;
				}


				// ========================== vlozeny kod - start  ==========================
				_wd->service();							// Feed the dog.
				plus_bin.timeout = plus_all.timer.read_ms();		// Aktualizace casu.
				uint32_t parts_cntr = bin_struct->item.cntr;
				uint32_t block_cnt = bin_block_cnt(bin_struct->item.len);

				PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Prijat balicek parts_cntr=%d, celkem block_cnt=%d\n", print_itf(), parts_cntr, block_cnt);
				// ========================== vlozeny kod - konec  ==========================


				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] adress=0x%08X, offset=0x%08X\n", print_itf(), INTPART_BACKUP, plus_bin.d.offset);
				char pom = _int_mem->write_data(INTPART_BACKUP, plus_bin.d.offset, bin_struct->item.data, arrived_data_len, false);


				// Prevezmu data a nakopiruju si je do bufferu.
				plus_bin.d.offset += arrived_data_len;		// Tolik Bytu mam v bufferu.
				plus_bin.timeout = plus_all.timer.read_ms();		// Aktualizace casu.



				// Pokud je to POSLEDNI blok, USPESNE ukoncim prenos a zavolam na DEVICE callback.
				// Callback o uspesnem ukonceni prenosu binarky na Yodovi neni potreba, ptz Homer se pta pravidelne na progress.
				if((bin_struct->item.cntr + 1) == bin_block_cnt(bin_struct->item.len)){
					PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Prijmul jsme posledni blok binarky.\n", print_itf());

					uint32_t bin_type = (uint32_t) bin_struct->item.type;
					uint32_t bin_len = (uint32_t) bin_struct->item.len;


					/*
					 * ULOZI INFORMACE O CERSTVE PRIJATE BINARCE
					 */
					/*
					 * todo: tady by se vubec binarka nemela vyrabet a mel by se predat primo pointer na strukturu bin_backup
					 */
					// struct represents backup firmware
					struct_binary bin_backup;
					// set to default
					defaults_struct_bin(&bin_backup);

					// save size to struct
					bin_backup.size = bin_len;
					/*
					 * TODO: REST OF PARAMETERS!!!
					 */


					PROT_PLUS_BIN_DEBUG("parametry _sender_callback_bin_transfered pred volanim: %d, %d\n", bin_type, bin_len);
					if(_sender_callback_bin_transfered){
						_sender_callback_bin_transfered.call(bin_type);
					}
					plus_bin.state = BIN_STATE_NONE;
					plus_all.state = PLUS_STATE_READY;	// Na device obsazenost konci poslednim prihmutym balikem dat.
					PROT_PLUS_TRACE("[PLUS][%s] >>> READY 35\n", print_itf());
				}
				break;
		}
#endif
	}



	/**
	 * Prenos balicku (transakce) binarky se nevydaril, ale bin_state_machine() PLUSka si to osefuje sam.
	 * Base vrstva dokoncila prenos balicku, sice s chybou, ale bin_block_cntr neinkrementuju a
	 * proto se posle zase stejny balicek.
	 */
	void plus_bin_callback_tx_failed(void){
#if defined(TARGET_BYZANCE_YODAG2)
		PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] bin trasaction failed (%d/%d)\n", print_itf(), plus_bin.y.block_err_cntr, PROT_PLUS_BIN_REPEAT);
		plus_bin.y.wait_for_base = false;
		plus_bin.y.block_err_cntr++;					// Inkrementuju si pocitadlo chyb.
		plus_bin.timeout = plus_all. timer.read_ms();	// Aktualizuju si timeout.
#endif
	}


#if defined(TARGET_BYZANCE_YODAG2)
	/**
	 * Funkce volana odesilatelem binarky (= Yoda) pri selhani prenosu.
	 * Tzn. az po vycerpani vsech pokusu o poslani daneho balicku.
	 */
	void binary_transfer_tx_failed(void){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Binary transfer failed.\n", print_itf());
		if(_sender_callback_bin_failed){
			_sender_callback_bin_failed.call(plus_bin.y.len, plus_bin.y.send_short_id, plus_bin.y.type);
		}

		plus_bin.block_cntr = 0;				// Pcoitadlo balicku vynuluju (mozna to delalo problem pri initu dalsiho prenosu).
		plus_bin.state = BIN_STATE_NONE;		// Prenos binarky se cel yukoncuje.
		plus_all.state = PLUS_STATE_READY;	// Plus vrstva uz bude taky volna.
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 36\n", print_itf());
	}
#endif


	/**
	 * Funkce volana prijemce binarky (= Device) pri selhani prenosu.
	 */
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void binary_transfer_rx_failed(void){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Prijem binarky selhal.\n", print_itf());

		char pom;

		// struct represents backup firmware
		struct_binary bin_backup;

		// set to default
		defaults_struct_bin(&bin_backup);

		pom = _int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));
		if(pom != HAL_OK){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] FLASH B error = %d.\n", print_itf(), pom);
		}

		plus_bin.block_cntr = 0;
		plus_bin.state = BIN_STATE_NONE;
		plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_TRACE("[PLUS][%s] >>> READY 37\n", print_itf());
	}
#endif



	// ###################################################################################################
	// ###################################################################################################
	// ###
	// ### Getters, setters, debug, other
	// ###
	// ###################################################################################################
	// ###################################################################################################
	char * print_itf(void){
		static char pole[20];

		switch(_my_itf){
			case ITF_NRF:
				sprintf(pole, "NRF");
				break;
			case ITF_RS485:
				sprintf(pole, "485");
				break;
			case ITF_ERROR:
				sprintf(pole, "ITF_ERROR");
				break;
			case ITF_UNKNOWN:
				sprintf(pole, "ITF_UNKNOWN");
				break;
			default:
				sprintf(pole, "ITF - default default default");

		}
		return pole;
	}

	void print_data_type(PLUS_DATA_TYPE type){
		switch(type){
			case PLUS_TYPE_USER:
				PROT_PLUS_INFO("[PLUS][%s] PLUS_TYPE_USER\n", print_itf());
				break;
			case PLUS_TYPE_ENUM:
				PROT_PLUS_INFO("[PLUS][%s] PLUS_TYPE_ENUM\n", print_itf());
				break;
			case PLUS_TYPE_BIN:
				PROT_PLUS_INFO("[PLUS][%s] PLUS_TYPE_BIN\n", print_itf());
				break;
			case PLUS_TYPE_BEACON:
				PROT_PLUS_INFO("[PLUS][%s] PLUS_TYPE_BEACON\n", print_itf());
				break;
			case PLUS_TYPE_PING:
				PROT_PLUS_INFO("[PLUS][%s] PLUS_TYPE_PING\n", print_itf());
				break;
			default:
				PROT_PLUS_INFO("[PLUS][%s] ERROR - neplatny data typ E (%d)\n", print_itf(), type);
		}
	}


	void print_ready(void){
		PROT_PLUS_STATE_INFO("[PLUS][%s] plus_state=%d,  ", print_itf(), plus_all.state);
		PROT_PLUS_STATE_INFO("bin_state=%d,  ", plus_bin.state);
		PROT_PLUS_STATE_INFO("enum_state=%d,  ", plus_enum.state);
		PROT_PLUS_STATE_INFO("base is_ready=%s\n", _bus->get_base()->is_ready() ? "TRUE" : "FALSE");
	}

	inline BIN_STATE getBinState() const {
		return plus_bin.state;
	}

	inline ENUM_STATE getEnumState() const {
		return plus_enum.state;
	}

	inline PLUS_STATE getPlusState() const {
		return plus_all.state;
	}
};



#endif /* BYZANCE_PROTOCOLPLUS_H_ */
