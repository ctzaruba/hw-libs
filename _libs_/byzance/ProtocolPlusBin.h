/*
 * ProtocolPlusBin.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_PROTOCOLPLUSBIN_H_
#define BYZANCE_PROTOCOLPLUSBIN_H_


#include "ProtocolPlusCommon.h"
#include "Countdown.h"
#include "byzance_debug.h"


#include "support_functions.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "struct_binary.h"
#include "StructRoutines.h"



#define PROT_PLUS_BIN_BLOCK_LEN 			((uint32_t) 452)	// Datova velikost balicku binarky odesilane v ramci jedne transakce. Nesmi prekrocit PROT_PLUS_PCKT_DATA_LEN (
#define PROT_PLUS_BIN_SUB_HEAD_LEN 			((uint32_t) 10)		// Subhlavicka binarky ma 8B, ale dalsi 2 jsou, aby cislo 452 bylo delitelne 4 beze zbytku.
#define PROT_PLUS_BIN_REPEAT				((uint32_t) 3)		// Kolirkat se Plus vrstva pokusu zopakovat cely proces vyslani transakce.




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
	BIN_STATE_FLASH_CLEANED_SEND,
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
		//uint8_t						buffer[INTMEM_DEVICE_PAGE_SIZE + BASE_TRANSACTION_MAX_DATA_LEN + 20];	// velikost page ve FLASH + jedna transakce (= nehorsi pripad), neco navic pro jistotu.
		//uint8_t 					buffer_temp[BASE_TRANSACTION_MAX_DATA_LEN + 20];	// Co zbyde po prepsani page do FLASH.
    }d;
#endif
} BinControlTypeDef;




class ProtocolPlusBin{

protected:
	ProtocolBase 											* _base = NULL;
	ProtocolPlusCore 										* _core = NULL;
	ItfEnum_TypeDef											* _my_itf = NULL;

	Watchdog                           			 			* _wd = NULL;

	BinControlTypeDef										_plus_bin;
	BinTransactionStructTypeDef								_transaction_bin;


#if defined(TARGET_BYZANCE_YODAG2)
	 ExtMem 												* _ext_mem = NULL;
	 Callback<void(uint32_t, int16_t, BIN_TYPE)> 			_sender_callback_bin_failed;			// Prenos binarky selhal.
#endif
#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
	IntMem 													* _int_mem = NULL;
	Callback<void(uint8_t)> 								_sender_callback_bin_transfered;		// Prenos binarky byl uspesny dokoncen.
#endif






public:
	ProtocolPlusBin(ProtocolBase * base, ProtocolPlusCore * core);

#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type);
	uint32_t get_update_status(void);
#endif



#if defined(TARGET_BYZANCE_YODAG2)
	void plus_bin_attach_ext_mem(ExtMem * ext_mem){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] attach_ext_mem\n", print_itf(*_my_itf));
		_ext_mem = ext_mem;
	}

	template<typename Tloc>
	void attach_sender_callback_bin_failed(Tloc *object, void (Tloc::*member)(uint32_t, int16_t, BIN_TYPE)) {
		_sender_callback_bin_failed.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void plus_bin_attach_int_mem(IntMem * int_mem){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] attach_int_mem\n", print_itf(*_my_itf));
		_int_mem = int_mem;
	}

	template<typename Tloc>
	void attach_sender_callback_binary_transfered(Tloc *object, void (Tloc::*member)(uint8_t)) {
		_sender_callback_bin_transfered.attach(object, member);
	}
#endif

	void plus_bin_attach_wd(Watchdog * wd);






	inline void state_machine(void);




	/**
	 * Dokonceni vysilani jedne transakce z prenosu binarky (tj. prenos jednoho balicku binarky se dokoncil).
	 */
	void plus_bin_callback_tx_finished(BinTransactionStructTypeDef * outcomming_data);


	/**
	 * Dokonceni prijmu jedne transakce z prenosu binarky (tj. prenos jednoho balicku binarky se dokoncil).
	 */
	void plus_bin_callback_rx_finished(BinTransactionStructTypeDef * bin_struct);





	/**
	 * Prenos balicku (transakce) binarky se nevydaril, ale bin_state_machine() PLUSka si to osefuje sam.
	 * Base vrstva dokoncila prenos balicku, sice s chybou, ale bin_block_cntr neinkrementuju a
	 * proto se posle zase stejny balicek.
	 */
	void plus_bin_callback_tx_failed(void){
#if defined(TARGET_BYZANCE_YODAG2)
		PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] bin trasaction failed (%d/%d)\n", print_itf(*_my_itf), _plus_bin.y.block_err_cntr, PROT_PLUS_BIN_REPEAT);
		_plus_bin.y.wait_for_base = false;
		_plus_bin.y.block_err_cntr++;					// Inkrementuju si pocitadlo chyb.
		_plus_bin.timeout = _timer->read_ms();			// Aktualizuju si timeout.
#endif
	}


#if defined(TARGET_BYZANCE_YODAG2)
	/**
	 * Funkce volana odesilatelem binarky (= Yoda) pri selhani prenosu.
	 * Tzn. az po vycerpani vsech pokusu o poslani daneho balicku.
	 */
	void binary_transfer_tx_failed(void){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Binary transfer failed.\n", print_itf(*_my_itf));
		if(_sender_callback_bin_failed){
			_sender_callback_bin_failed.call(_plus_bin.y.len, _plus_bin.y.send_short_id, _plus_bin.y.type);
		}

		_plus_bin.block_cntr = 0;				// Pcoitadlo balicku vynuluju (mozna to delalo problem pri initu dalsiho prenosu).
		_plus_bin.state = BIN_STATE_NONE;		// Prenos binarky se cel yukoncuje.
		_core->plus_all.state = PLUS_STATE_READY;	// Plus vrstva uz bude taky volna.
		PROT_PLUS_BIN_TRACE("[PLUS][%s] >>> READY 36\n", print_itf(*_my_itf));
	}
#endif


	/**
	 * Funkce volana prijemce binarky (= Device) pri selhani prenosu.
	 */
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void binary_transfer_rx_failed(void){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Prijem binarky selhal.\n", print_itf(*_my_itf));

		char pom;

		// struct represents backup firmware
		struct_binary bin_backup;

		// set to default
		defaults_struct_bin(&bin_backup);

		pom = _int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));
		if(pom != HAL_OK){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] FLASH B error = %d.\n", print_itf(*_my_itf), pom);
		}

		_plus_bin.block_cntr = 0;
		_plus_bin.state = BIN_STATE_NONE;
		_core->plus_all.state = PLUS_STATE_READY;
		PROT_PLUS_BIN_TRACE("[PLUS][%s] >>> READY 37\n", print_itf(*_my_itf));
	}
#endif




	/**
	 * Ze zadane delky binarky [B] spocita, na kolik transakci se musi rozdelit.
	 */
	uint16_t bin_block_cnt(uint32_t bin_len){
		uint16_t pom = bin_len/PROT_PLUS_BIN_BLOCK_LEN;
		if(bin_len !=  pom * PROT_PLUS_BIN_BLOCK_LEN){
			pom++;
		}
		return pom;
	}


	inline BIN_STATE getBinState() const {
		return _plus_bin.state;
	}
};


#endif /* BYZANCE_PROTOCOLPLUSBIN_H_ */
