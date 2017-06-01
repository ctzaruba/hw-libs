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
#include "Watchdog.h"
#include "byzance_debug.h"


#include "support_functions.h"
#include "IntMem.h"
#include "intmem_config.h"
#include "struct_binary.h"
#include "StructRoutines.h"



#define PROT_PLUS_BIN_BLOCK_LEN 			((uint32_t) 452)	// Datova velikost balicku binarky odesilane v ramci jedne transakce. Nesmi prekrocit PROT_PLUS_PCKT_DATA_LEN (
#define PROT_PLUS_BIN_SUB_HEAD_LEN 			((uint32_t) 10)		// Subhlavicka binarky ma 8B, ale dalsi 2 jsou, aby cislo 452 bylo delitelne 4 beze zbytku.
#define PROT_PLUS_BIN_REPEAT				((uint32_t) 3)		// Kolirkat se Plus vrstva pokusu zopakovat cely proces vyslani transakce.

#define PROT_PLUS_BIN_TIMEOUT_MAIN			((uint32_t) 5000)	// Hlidani zaseknuti celeho prenosu binarky.
#define PROT_PLUS_BIN_TIMEOUT_ERASE			((uint32_t) 500)	// Jak casto se Yoda dorazu Device, jestli uz si Device zformatoval FLASH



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
// Stavy !stavove masiny! prenosu binarek.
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

// Faze, ve ktere je prenaseni binarek. Yoda/Device !si vymenuji! tyto hodnoty, aby se navzajem informovaly o prubehu.
enum BIN_PHASE : uint8_t{
	BIN_PHASE_ERASE = 0,		// Yoda chce, aby si Device zformatoval interni FLASH pamet.
	BIN_PHASE_CLEANED,			// Device rika, ze interni FLASH pamet je zfromatovana a Device je pripraveny prijimat data.
	BIN_PHASE_UPLOAD,			// Yoda posila data binarky na Device.
	BIN_PHASE_ERR				// Chybovy stav.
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
    Countdown						timeout_main;
    int16_t							block_cntr;
    BIN_TYPE						type;

#if defined(TARGET_BYZANCE_YODAG2)
    struct Yoda{
        int16_t						send_short_id;
        uint32_t					len;
        int16_t						block_size;
        bool						wait_for_base;
        uint16_t					block_err_cntr;		// Pocitadlo TxFailed volani od Base vrstvy (pocet failu pri prenosu balicku).
        Countdown					timeout_erase;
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
	 Callback<void(const bool, const BIN_TYPE)> 			_plus_bin_callback_bin_tx_end;			// Prenos binarky byl dokoncen.
#endif
#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
	IntMem 													* _int_mem = NULL;
	Callback<void(const bool, const BIN_TYPE)> 				_plus_bin_callback_bin_rx_end;			// Prenos binarky byl dokoncen.
	Callback<void(void)> 									_plus_bin_callback_bin_rx_start;			// Prenos binarky prave zacal.
#endif



	uint16_t bin_block_cnt(uint32_t bin_len);


#if defined(TARGET_BYZANCE_YODAG2)
	void binary_transfer_tx_failed(void);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void binary_transfer_rx_failed(void);
#endif






public:
	ProtocolPlusBin(ProtocolBase * base, ProtocolPlusCore * core);

	void state_machine(void);
	void plus_bin_attach_wd(Watchdog * wd);
	inline BIN_STATE get_bin_state() const;

	void plus_bin_handler_tx_finished(const Transaction_TX_t * tx_data);
	void plus_bin_handler_rx_finished(Transaction_RX_t * rx_data);
	void plus_bin_handler_tx_failed(void);



#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type);
	uint32_t get_update_status(void);

	void plus_bin_attach_ext_mem(ExtMem * ext_mem){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] attach_ext_mem\n", print_itf(*_my_itf));
		_ext_mem = ext_mem;
	}

	template<typename Tloc>
	void attach_plus_bin_callback_tx_end(Tloc *object, void (Tloc::*member)(const bool, const BIN_TYPE)) {
		_plus_bin_callback_bin_tx_end.attach(object, member);
	}
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void plus_bin_attach_int_mem(IntMem * int_mem){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] attach_int_mem\n", print_itf(*_my_itf));
		_int_mem = int_mem;
	}

	template<typename Tloc>
	void attach_plus_bin_callback_rx_end(Tloc *object, void (Tloc::*member)(const bool, const BIN_TYPE)) {
		_plus_bin_callback_bin_rx_end.attach(object, member);
	}


	template<typename Tloc>
	void attach_plus_bin_callback_rx_start(Tloc *object, void (Tloc::*member)(void)) {
		_plus_bin_callback_bin_rx_start.attach(object, member);
	}
#endif
};


#endif /* BYZANCE_PROTOCOLPLUSBIN_H_ */
