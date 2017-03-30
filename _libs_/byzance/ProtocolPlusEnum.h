/*
 * ProtocolPlusEnum.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSENUM_H_
#define BYZANCE_PROTOCOLPLUSENUM_H_


#include "ProtocolPlusCommon.h"
#include "Countdown.h"
#include "byzance_debug.h"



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




#define	ID_REPEAT_PERIOD					((int32_t)2400)		// Casova zakladna pro opakovani vymeny Short-Full.
#define	ID_REPEAT_ATTEMPT					((uint8_t)12)		// Kolikrat se Device pokusi o enuemraci, pak se Device prestane aktivne snazit.


#define	ID_EXCHANGE_STEP_1					((uint8_t)0)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).
#define	ID_EXCHANGE_STEP_2					((uint8_t)1)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).
#define	ID_EXCHANGE_STEP_3					((uint8_t)2)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).
#define	ID_EXCHANGE_STEP_4					((uint8_t)3)		// Faze enumace (vymeny Short-Full ID mezi Yodou a Device).

#define RADIO_NRF_ADDRESS_SERVICE			((uint32_t)0xCC01DD23)					// Vychozi adresa pro vysilani na bezdratu.
#define RADIO_NRF_BEACCON_CNTR				((uint32_t)3)							// Kolikrat za sebou chci poslat beacon s novou adresou.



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
    uint8_t 						full_id[25];
    int16_t							short_id;
    uint8_t							repeat;			// - fixme dev????
    int32_t							step_time;		// Cas posledniho stepu - fixme dev + yoda??
    Countdown						failed_timeout;	// Cas posledniho opakovani - fixme dev????
    Countdown						repeat_time;
    Countdown						radio_back_time;
    bool							radio_back_bool;
} EnumControlStructTypeDef;


class ProtocolBase;
class ProtocolPlusCore;



class ProtocolPlusEnum{
protected:
	ProtocolBase 											* _base = NULL;;
	ProtocolPlusCore 										* _core = NULL;;
	ItfEnum_TypeDef											* _my_itf = NULL;;

	//Timer													* _timer = NULL;
	EnumControlStructTypeDef								_plus_enum;
	EnumTransactionStructTypeDef							_transaction_enum;


#if defined(TARGET_BYZANCE_YODAG2)
	Callback<void(const  char*)> 							_plus_enum_callback_new_device_found;
	Callback<void(void)> 									_plus_enum_callback_enum_tx_failed;

#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	Callback<void(const int16_t)> 							_plus_enum_callback_connection_change;
#endif




public:
	ProtocolPlusEnum(ProtocolBase * base, ProtocolPlusCore * core);




#if defined(TARGET_BYZANCE_YODAG2)
	template<typename Tloc>
	void attach_plus_enum_callback_new_device_found(Tloc *object, void (Tloc::*member)(const char *)) {
		_plus_enum_callback_new_device_found.attach(object, member);
	}

	template<typename Tloc>
	void attach_plus_enum_callback_enum_tx_failed(Tloc *object, void (Tloc::*member)(void)) {
		_plus_enum_callback_enum_tx_failed.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	template<typename Tloc>
	void attach_plus_enum_callback_connection_change(Tloc *object, void (Tloc::*member)(const int16_t)) {
		_plus_enum_callback_connection_change.attach(object, member);
	}
#endif




	 void state_machine(void);


	/**
	 * Pripraveni promennych na znovuopakovani enuemrace (enum state machine to odstaruje sam).
	 */
	void plus_enum_process_failed_operation(void);


	/**
	 * Odstartuje vynucenou enumeraci (jeji opakovani).
	 * Kdyz na odesilani teto zpravy nevyjde cas (BASE porad obsazena), neresi se to.
	 * Bude na vyssi vrstve, aby si to zopakovala. Taky tyto prikazy posilam bez ACK.
	 *
	 * Zprava funguje jak na unicast, tak broadcast.
	 */
	uint8_t plus_enum_force(bool broadcast, bool brute, int16_t device_index);


	void plus_enum_handler_rx_finished(PureRxDataStructTypeDef * rx_data);
	void plus_enum_handler_tx_finished(const PureTxDataStructTypeDef * tx_data);
	void plus_enum_handler_tx_failed(void);



/**
 * Funkce volana callbackem plus_enum_handler_rx_finished pro zpracovani dorucenych dat enumerace (= vlastni proces enumerace).
 */
void plus_enum_process(EnumTransactionStructTypeDef * incomming_data);


// todo fakt se to pouziva nekde?

#if defined(TARGET_BYZANCE_WRLSKITG2)
	/*
	 * Vraci cas posledniho zacatku enumerace.
	 */
	uint32_t get_enum_repeat_time(void);

	void set_enum_repeat_time(uint32_t ii);
#endif




	void restart_enumeration(void);

	ENUM_STATE getEnumState(void) const;
};


#endif /* BYZANCE_PROTOCOLPLUSENUM_H_ */
