/*
 * ProtocolPlusCore.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSCORE_H_
#define BYZANCE_PROTOCOLPLUSCORE_H_


#include "ByzanceCore.h"
#include "byzance_debug.h"
#include "ProtocolDefinitions.h"
#include "ProtocolPckt.h"
#include "ProtocolBase.h"
#include "ProtocolPlusUser.h"
#include "ProtocolPlusCommon.h"

#include "Watchdog.h"





#ifndef PROT_PLUS_CORE_DEBUGGING
#define PROT_PLUS_CORE_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if PROT_PLUS_CORE_DEBUGGING
	#if PROT_PLUS_CORE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_PLUS_CORE_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_PLUS_CORE_LOG(...);		{}
	#endif

	#if PROT_PLUS_CORE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_PLUS_CORE_ERROR(...);	ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_PLUS_CORE_ERROR(...);	{}
	#endif

	#if PROT_PLUS_CORE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_PLUS_CORE_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_PLUS_CORE_WARNING(...);	{}
	#endif

	#if PROT_PLUS_CORE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_PLUS_CORE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_PLUS_CORE_INFO(...);		{}
	#endif

	#if PROT_PLUS_CORE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_PLUS_CORE_DEBUG(...);	ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_PLUS_CORE_DEBUG(...);	{}
	#endif

	#if PROT_PLUS_CORE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_PLUS_CORE_TRACE(...);	ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_PLUS_CORE_TRACE(...);	{}
	#endif

#else
	#define PROT_PLUS_CORE_LOG(...);			{}
	#define PROT_PLUS_CORE_ERROR(...);		{}
	#define PROT_PLUS_CORE_WARNING(...);		{}
	#define PROT_PLUS_CORE_INFO(...);			{}
	#define PROT_PLUS_CORE_DEBUG(...);		{}
	#define PROT_PLUS_CORE_TRACE(...);		{}
#endif




#define	PLUS_BASE_ATTEMPT_USER				((uint32_t)32)		// Odesilani user dat - kolikrat se Plus vrstva pokusi odeslat transakci pres Base vrstuv nez vyhlasi error (= prevzeti dat Base vrstvou).
#define	PLUS_BASE_ATTEMPT_BIN				((uint32_t)32)		// Odesilani binarky - kolikrat se Plus vrstva pokusi odeslat transakci pres Base vrstuv nez vyhlasi error (= prevzeti dat Base vrstvou).



#define PROT_PLUS_PCKT_DATA_LEN				(BASE_TRANSACTION_MAX_DATA_LEN - sizeof(PlusHeadStructTypeDef))	// Max. delka dat, co je schopna odejit pres Plus vrstvu.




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
	int32_t								timeout;		// Meri, jak dlouho jsou data ve fronte k odeslani.

	bool								was_send;
	int8_t								send_cntr;		// Citac pokusu o predani/odeslan idat Base vrstvou.
	int8_t								send_treshold;	// Hranicni pocet pokusu o predani/odeslani dat do Base vrstvy.
} AllTransactionConfigStructTypeDef;









typedef struct AllControlStruct{
    //PLUS_STATE							state;						// Stav plus vrstvy.
    Timer								timer;						// Spolecny timer pro Plus vrstvu.
   // uint8_t								user_tx_failed_cntr;		// Kolikrat se ma Plus vrstva pokusit odeslat user data (MQTT msg) pri selhani


   // bool								base_to_plus_flag;			// Flag indikujici, ze se maji data predat z plus do base vrstvy
    CommonTransactionStructTypeDef		transaction_common;
    UserTransactionStructTypeDef		transaction_user;			// Fyzicka datova struktura posilana po sbernicich - urcena pro user data
    //EnumTransactionStructTypeDef		transaction_enum;
    //BinTransactionStructTypeDef			transaction_bin;
    //ServiceTransactionStructTypeDef		transaction_beacon;
   // ServiceTransactionStructTypeDef		transaction_ping;


	AllTransactionConfigStructTypeDef	config_queue[5];
	AllTransactionConfigStructTypeDef	* config_pointer = NULL;
}AllControlStructTypeDef;







class ProtocolPlusCore{
public:
    AllControlStructTypeDef									_plus_core;

    ProtocolPlusCore(ProtocolBase * base);

    void state_machine(void);


    bool plus_queue_busy(PLUS_DATA_TYPE type);
	int16_t plus_scheduler_add(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const int8_t send_treshold, const bool multiple = false, const bool need_ack = true);


	void attach_plus_core_callback_rx_finished(void (*function)(PureRxDataStructTypeDef*)) {
		_plus_core_callback_rx_finished.attach(function);
	}

	template<typename Tloc>
	void attach_plus_core_callback_rx_finished(Tloc *object, void (Tloc::*member)(PureRxDataStructTypeDef *)) {
		_plus_core_callback_rx_finished.attach(object, member);
	}

	void attach_plus_core_callback_tx_finished(void (*function)(const PureTxDataStructTypeDef *)) {
		_plus_core_callback_tx_finished.attach(function);
	}

	template<typename Tloc>
	void attach_plus_core_callback_tx_finished(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
		_plus_core_callback_tx_finished.attach(object, member);
	}

	void attach_plus_core_callback_overflow(void (*function)(void)) {
		_plus_core_callback_overflow.attach(function);
	}

	template<typename Tloc>
	void attach_plus_core_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
		_plus_core_callback_overflow.attach(object, member);
	}

	void attach_plus_core_callback_tx_failed(void (*function)(const PureTxDataStructTypeDef *)) {
		_plus_core_callback_tx_failed.attach(function);
	}

	template<typename Tloc>
	void attach_plus_core_callback_tx_failed(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
		_plus_core_callback_tx_failed.attach(object, member);
	}


	void attach_plus_core_callback_rejected_by_base(void (*function)(const AllTransactionConfigStructTypeDef *)) {
		_plus_core_callback_rejected_by_base.attach(function);
	}

	template<typename Tloc>
	void attach_plus_core_callback_rejected_by_base(Tloc *object, void (Tloc::*member)(const AllTransactionConfigStructTypeDef *)) {
		_plus_core_callback_rejected_by_base.attach(object, member);
	}










protected:
    Watchdog                                					* _wd = NULL;
    ProtocolBase 												* _base = NULL;
    ItfEnum_TypeDef												* _my_itf = NULL;;

    // Callbacky, pres ktere Plus Core vrstva posila udalosti do nadrazene Plus tridy
    // Pro Rx callback to nesmi byt const, ptz tam se nastavuje flag, ze data byla vyzvednuta.
    // Ostatni callbacky nemaji do dat co hrabat.
	Callback<void(PureRxDataStructTypeDef *)> 					_plus_core_callback_rx_finished;		// Prijem ukoncen uspesne.
	Callback<void(const PureTxDataStructTypeDef *)> 			_plus_core_callback_tx_finished;		// Odesilani ukonceno uspesne.
    Callback<void(void)> 										_plus_core_callback_overflow;			// Pretekl prijimaci buffer na transakce.
    Callback<void(const PureTxDataStructTypeDef *)> 			_plus_core_callback_tx_failed;			// Odesilani zacalo, ale bylo ukoncenou chybou.
    Callback<void(const AllTransactionConfigStructTypeDef *)> 	_plus_core_callback_rejected_by_base;	// Odesilani ani nezacalo, Base vrstva byla porad obsazena.


    // Funkce napojene na callbacky, ktere vyvolava nizsi Base vrstva (spojeni Plus Core vrstvy s Base).
	void plus_core_callback_tx_finished(const PureTxDataStructTypeDef * tx_data);
	void plus_core_callback_rx_finished(PureRxDataStructTypeDef * rx_data);
	void plus_core_callback_tx_failed(const PureTxDataStructTypeDef * tx_data);
	void plus_core_callback_overflow(void);




	void plus_core_state_machine(void);

    int16_t plus_scheduler_run();


	int16_t plus_queue_copy(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const int8_t send_treshold, const bool multiple = false, const bool need_ack = true);



	AllTransactionConfigStructTypeDef * plus_config_select_transaction_priority(void);
	AllTransactionConfigStructTypeDef * plus_config_select_transaction_tid(int16_t tid);

	void print_config_queue(void);
};

#endif /* BYZANCE_PROTOCOLPLUSCORE_H_ */
