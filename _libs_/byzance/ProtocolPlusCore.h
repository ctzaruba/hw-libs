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
#include "ProtocolPlusCommon.h"
#include "ProtocolPckt.h"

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
    //EnumTransactionStructTypeDef		transaction_enum;
    //BinTransactionStructTypeDef			transaction_bin;
    //ServiceTransactionStructTypeDef		transaction_beacon;
   // ServiceTransactionStructTypeDef		transaction_ping;


	AllTransactionConfigStructTypeDef	config_queue[5];
	AllTransactionConfigStructTypeDef	* config_pointer;
}AllControlStructTypeDef;







template <class W> class ProtocolPlusCore{
protected:
	W 														* _bus = NULL;
    Watchdog                                				* _wd = NULL;
    ItfEnum_TypeDef											* _my_itf;



public:
    AllControlStructTypeDef									plus_all;


    ProtocolPlusCore(W *bus, ItfEnum_TypeDef * my_itf){
    	_bus = bus;
    	_my_itf = my_itf;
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
		// print_data_type((PLUS_DATA_TYPE) plus_all.config_pointer->type);

		// Mam co poslat, vynuluju si pocateni hodnoty nastavim startovni flag.
		plus_all.base_to_plus_cntr = 0;

		return plus_all.config_pointer->tid;
	}




	int16_t plus_scheduler_add(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const bool multiple = false, const bool need_ack = true){
		// Kontrola vstupnich parametru.
		if(head_plus_data == NULL){
			PROT_PLUS_CORE_ERROR("[PLUS][%s] plus_scheduler_add - NULL trans_data\n", print_itf(*_my_itf));
			return -1;
		}

		PROT_PLUS_CORE_TRACE("[PLUS][%s] plus_scheduler_add entered (type=%d, data_len=%d, dest_id=0x%02X, multiple=%d, need_ack=%d)\n", print_itf(*_my_itf), type, data_len, dest_id, multiple, need_ack);
		print_data_type(type);

		// Nakopiruju data do config struktury s jednotlivymi prenosovymi typy.
		// Neuspech znamena uz naplnenou datovy config pro dany typ dat.
		int16_t tx_id = plus_queue_copy(head_plus_data, data_len, type, dest_id, multiple, need_ack);
		if(tx_id < 0){
			PROT_PLUS_CORE_WARNING("[PLUS][%s] plus_scheduler_add - plus_config_copy failed\n", print_itf(*_my_itf));
			return -2;
		}

		PROT_PLUS_CORE_TRACE("[PLUS][%s] plus_scheduler_add OK, TID=%d\n", print_itf(*_my_itf), tx_id);
		return tx_id;
	}



	// data_len - delka dal, co bych chtel poslat (delka MSG s JSON, velikost ping prikazu atd)
	int16_t plus_queue_copy(const uint8_t * head_plus_data, const int16_t data_len, const PLUS_DATA_TYPE type, const int16_t dest_id, const bool multiple = false, const bool need_ack = true){
		// Zpracovavam jen pokud dana struktura je volna.
		if(plus_queue_busy(type)){
			PROT_PLUS_CORE_DEBUG("[PLUS][%s] plus_queue_copy - config_queue IS busy (%d)\n", print_itf(*_my_itf), (int) type);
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
		PROT_PLUS_CORE_TRACE("[PLUS][%s] plus_queue_busy\n", print_itf(*_my_itf));

		// Debug vypis vstupni hodnoty.
		//print_data_type(type);

		// Zpracovavam jen validni typy dat.
		if((type != PLUS_TYPE_USER) && (type != PLUS_TYPE_BIN) && (type != PLUS_TYPE_ENUM) && (type != PLUS_TYPE_PING) && (type != PLUS_TYPE_BEACON)){
			PROT_PLUS_CORE_ERROR("[PLUS][%s] plus_config_copy - invalid input (%d)\n", print_itf(*_my_itf), (int) type);
			return true;
		}

		// Podivam se, jestli je dany typ uz aktualne zaplneny.
		if(plus_all.config_queue[type].busy){
			PROT_PLUS_CORE_DEBUG("[PLUS][%s] plus_queue_busy - type IS busy\n", print_itf(*_my_itf));
			return true;
		}

		PROT_PLUS_CORE_DEBUG("[PLUS][%s] plus_queue_busy - type NOT busy\n", print_itf(*_my_itf));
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
		PROT_PLUS_CORE_INFO("[PLUS][%s] print config queue STATUS: ", print_itf(*_my_itf));
		uint8_t i = 0;

		if(plus_all.config_queue[PLUS_TYPE_USER].busy){
			PROT_PLUS_CORE_INFO("USER=%4d, ", plus_all.config_queue[PLUS_TYPE_USER].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("USER=    , ");
		}

		if(plus_all.config_queue[PLUS_TYPE_ENUM].busy){
			PROT_PLUS_CORE_INFO("ENUM=%4d, ", plus_all.config_queue[PLUS_TYPE_ENUM].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("ENUM=    , ");
		}
		if(plus_all.config_queue[PLUS_TYPE_BIN].busy){
			PROT_PLUS_CORE_INFO("BIN=%4d, ", plus_all.config_queue[PLUS_TYPE_BIN].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("BIN=    , ");
		}
		if(plus_all.config_queue[PLUS_TYPE_BEACON].busy){
			PROT_PLUS_CORE_INFO("BEACON=%4d, ", plus_all.config_queue[PLUS_TYPE_BEACON].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("BEACON=    , ");
		}
		if(plus_all.config_queue[PLUS_TYPE_PING].busy){
			PROT_PLUS_CORE_INFO("PING=%4d\n", plus_all.config_queue[PLUS_TYPE_PING].tid);
			i++;
		}else{
			PROT_PLUS_CORE_INFO("PING=    \n");
		}

		if(i > 1){
			PROT_PLUS_CORE_INFO("\n[PLUS][%s] OBASAZENO VICE CASTI QUEUE\n\n\n", print_itf(*_my_itf));
		}
	}



};



#endif /* BYZANCE_PROTOCOLPLUSCORE_H_ */
