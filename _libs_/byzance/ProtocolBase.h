/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Protocol.h
 * Author: Viktor
 *
 * Created on 24. června 2016, 11:32
 */

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "ByzanceMacros.h"
#include "support_functions.h"
#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "ProtocolBasePcktBuff.h"
#include "rtos.h"
#include "DevList.h"
#include "byzance_debug.h"

#if defined(TARGET_BYZANCE_YODAG2)
#include "ExtMem.h"
#include "extmem_config.h"
#include "mbed.h"
#endif

#include "ProtocolDriverBase.h"



#ifndef PROT_BASE_DEBUGGING
#define PROT_BASE_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if PROT_BASE_DEBUGGING
	#if PROT_BASE_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define PROT_BASE_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define PROT_BASE_LOG(...);			{}
	#endif

	#if PROT_BASE_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define PROT_BASE_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define PROT_BASE_ERROR(...);		{}
	#endif

	#if PROT_BASE_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define PROT_BASE_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define PROT_BASE_WARNING(...);		{}
	#endif

	#if PROT_BASE_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define PROT_BASE_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define PROT_BASE_INFO(...);		{}
	#endif

	#if PROT_BASE_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define PROT_BASE_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define PROT_BASE_DEBUG(...);		{}
	#endif

	#if PROT_BASE_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define PROT_BASE_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define PROT_BASE_TRACE(...);		{}
	#endif

#else
	#define PROT_BASE_LOG(...);				{}
	#define PROT_BASE_ERROR(...);			{}
	#define PROT_BASE_WARNING(...);			{}
	#define PROT_BASE_INFO(...);			{}
	#define PROT_BASE_DEBUG(...);			{}
	#define PROT_BASE_TRACE(...);			{}
#endif




#define	PROT_BASE_BUFFER_SIZE 					((uint32_t) BASE_TRANSACTION_MAX_DATA_LEN + 25)	// Velikost datovych buffer na urovni Base vrstvy.

/*
 * Udělat z tohoto enum
 */


/*
 * CONNECTION TYPE
 */
typedef enum : int{
	PROT_BASE_SEND_MAX_DATA_LEN 			= -1,	// Predana data jsou prilis dlouha a Base vrstva je nezvladne prenest - data nebyla prevzata..
	PROT_BASE_SEND_MUTEX_LOCK_FAILED		= -2,	// Neuspech pri zamykani mutexu - data nebyla prevzata..
	PROT_BASE_SEND_NOT_READY				= -3,	// Base odmita data prevzit, ptz je zaneprazdnena odesilanim neceho jineho - data nebyla prevzata.
	PROT_BASE_SEND_FREE_TIME_SLOT_FIRTS 	= -4,	// Base by chtela odeslat, ale nepovedlo se ji na sbernici najit volne casove okno - data nebyla prevzata..
	PROT_BASE_SEND_FREE_TIME_SLOT_SECOND	= -5,	// Druha faze overovani volnosti sbernice selhala - data nebyla prevzata.
	PROT_BASE_SEND_FREE_TIME_SLOT_THIRD		= -6	// Treti faze overovani volnosti sbernice selhala - data nebyla prevzata.
} BaseSendError_t;


// Nevyjssi obecne stavy teto vrstvy.
enum ENUM_BASE_STATES : uint8_t{
	BASE_STATE_READY = 0, 		// Volno, nevysila ani neprijima.
	BASE_STATE_BUSY_TX,			// Obsazeno vysilanim.
	BASE_STATE_BUSY_RX			// Obsazeno prijmem.
};

// Stavy bufferu s prijatymi daty.
enum ENUM_PICKED_UP_STATES : uint8_t{
	PICKED_UP_STATES_EMPTY = 0, 		// Buffer je prazdny - uzivatel z nej nema cist a ani se do neho nezapisuji nova data.
	PICKED_UP_STATES_DATA_PREPARED,		// Buffer ma data, ktera si uzivatel muze zpracovavat.
	PICKED_UP_STATES_DATA_PICKED,		// Znacka, ze si uzivatel vsechna data uz vyzvedl.
	PICKED_UP_STATES_BUSY				// Protokol buffer prave plni a uzivatel na to nema sahat.
};


// Struktura pro cista prijata data.
typedef struct PureRxDataStruct{
	uint8_t					data[PROT_BASE_BUFFER_SIZE];	// Dvojita pamet pro cista data prijmuta behem jedne transakce.
	uint32_t				data_buff_filled;			// Aktualni obsazenost pracovniho bufferu.
	int16_t					src_short_id;				// Short ID odesilatele dat.
	ENUM_PICKED_UP_STATES	picked_up;					// Byla uz data vyzvednuta vyssi vrstvou?
	uint32_t				time;						// Cas, kdy byla struktura pripravena k vyzvednuti.
	int16_t					tid;						// transaction ID - ID cele transakce (na sbernici pak poznam, ze pckty se stejnym id transakce patri k sobe).
}PureRxDataStructTypeDef;


// Struktura pro odesilana data (= data posilana na sbernici + ridici promenne).
typedef struct PureTxDataStruct{
	uint8_t					data[PROT_BASE_BUFFER_SIZE];	// Cista data k odeslani behem jedne transakce.
	uint16_t				data_len;					// Delka cistych  dat k odeslani.
	int16_t					dest_short_id;				// Short ID prijemce dat.
	int16_t					last_valid_pckt_num;		// Cislo posledniho prijateho ACK pcktu.
	// todo: nemělo by to být součást této struktury, ale někde v kódu
	int16_t					pckt_repeat_cntr;			// Kolikrat jsem opakoval vysilani pcktu.
	int16_t					tid;						// ID cele transakce (na sbernici pak poznam, ze pckty se stejnym id transakce patri k sobe).
	bool					need_ack;					// Informace, jestli je ACK vyzadovano, nebo neni.
}PureTxDataStructTypeDef;




// Hlavni struktura pro prijem/vysilani v ramci teto vrstvy.
typedef struct TransactionStruct{
	ProtocolBasePcktBuff 	pckt_buff_array[2];				// Prijimaci buffery na pckty.
	ProtocolBasePcktBuff 	*pckt_buff_working = NULL;		// Pointer na pracovni prijimaci buffer pcktu.

	PureTxDataStructTypeDef tx_data;

	int16_t					rx_last_data_pckt_num;			// Cislo poslednihi prijateho pcktu.
	int16_t					tid_last;						// ID naposledy uspesne dokoncene transakce (osetreni situace, kdy se ztrati ACk na posledni data pckt).


	PureRxDataStructTypeDef	rx_data[2];						// Struktury s cistymi prijatymi daty.
	PureRxDataStructTypeDef	*rx_data_work;					// Pointer n aktualni pracovni strukturu.


	bool					wait_for_ack;				// Rika, jestli tato instance ted ceka na ACK pckt.
	ENUM_BASE_STATES		state;						// Rika, jestli odesilam, prijimam a nebo mam volno.
	bool					do_shorter_wait;			// Iff prenasim za sebou nekolik transakci, je dobre mezi nimi delat kratsi pauzy. Flag rika 'delej kratsi pauzy'.
}TransactionStructTypeDef;



typedef struct {
	   int16_t				my_short_id;	// Short ID daneho zarizeni.

#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_YODAG2)
	  // uint32_t 			radio_address;	// HW adresa cipu pro bezdrat. Packety se vyslou vzdy s adresou obsazenou v teto promenne.
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
	   StateEnum_TypeDef	state;			// Komunikacni stav zarizeni.
	   uint64_t				yoda_hash;		// Hash Yody, ke kteremu device patri.
#endif
} DeviceStateStructTypeDef;







void create_data_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t src_id, const uint8_t* data, uint16_t data_len, uint16_t pckt_cntr, bool is_ack, bool need_ack, int16_t hops_cntr, int16_t transaction_id);
void create_ack_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t src_id, int16_t ack_pckt_num, int16_t hops_cntr, int16_t transaction_id);


class ProtocolBase {
	public:

		ProtocolBase(ProtocolDriverBase * driver, ItfEnum_TypeDef my_itf);


		void state_machine(void);

		void attach_my_short_id(DeviceStateStructTypeDef * my_id);
		void set_my_short_id(int16_t my_short_id);
		ItfEnum_TypeDef * get_my_itf(void);
		int16_t get_my_short_id(void);

#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		void set_my_state(StateEnum_TypeDef my_state);
		StateEnum_TypeDef get_my_state(void);
		void set_yoda_hash(uint64_t hash);
		uint64_t get_yoda_hash(void);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
		/*uint32_t get_my_last_received_data_time(void){
			//PROT_BASE_TRACE("[get_my_radio_address]\n");

			//fixme opravit return
			return 0;	//_driver->get_timeout()->get_my_last_received_data_time();
		}*/
#endif


		ProtocolBasePcktBuff * get_working_buff(void);
		void clear_pckt_buffers(void);
		uint8_t get_rx_data(PureRxDataStructTypeDef ** buff);
		bool is_ready(void);

		bool writeable();

		/*
		 * @param timeout - kolik ms bude driver čekat na odeslání; default 0 -> pošle hned
		 */
		int16_t send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack, int16_t tx_id, uint8_t timeout=0);

		void attach_base_callback_rx_finished(void (*function)(PureRxDataStructTypeDef*)) {
			base_callback_rx_finished.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_rx_finished(Tloc *object, void (Tloc::*member)(PureRxDataStructTypeDef *)) {
			base_callback_rx_finished.attach(object, member);
		}

		void attach_base_callback_tx_finished(void (*function)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_finished.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_tx_finished(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_finished.attach(object, member);
		}

		void attach_base_callback_overflow(void (*function)(void)) {
			base_callback_overflow.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
			base_callback_overflow.attach(object, member);
		}

		void attach_base_callback_tx_failed(void (*function)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_failed.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_tx_failed(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_failed.attach(object, member);
		}


#if defined(TARGET_BYZANCE_YODAG2)
		uint32_t get_monitor_radio_cntr(void);
		void set_monitor_radio_cntr(uint32_t cntr);
#endif

		TransactionStructTypeDef 							*_transaction_struct = NULL;



	protected:
		ProtocolDriverBase									* _driver;
		ItfEnum_TypeDef										_my_itf;						// pouze pro potreby debugu
		DeviceStateStructTypeDef 							* _my_id = NULL;			// Pointer na moje vlastni short ID (prijimam pckty s timto ID)
		uint32_t											_monitor_radio_cntr;	// Zaznamenavai aktivity  pro monitoring obsazenosti adresy bezdratu.

		int32_t			first_pckt_time;
		int16_t			first_pckt_tid;
		int16_t			last_pckt_tid;
		uint16_t		last_pckt_cntr;

		Callback<void(PureRxDataStructTypeDef *)> 			base_callback_rx_finished;	// Tady je potreba hrabat na flag vyzvednuti dat.
		Callback<void(const PureTxDataStructTypeDef *)> 	base_callback_tx_finished;
	    Callback<void(void)> 								base_callback_overflow;
	    Callback<void(const PureTxDataStructTypeDef *)> 	base_callback_tx_failed;	// Rozhodne nechci, aby se do toho pres callback hrabalo.


		void set_rx_data_buff(uint8_t i);

		uint8_t get_rx_data_buff_activ(void);void switch_rx_data_buff(void);

		void clear_rx_data_buff_work(void);

		void pick_up_pure_data(const BasePcktUnionTypeDef * pPckt, uint16_t real_data_len);

		void inline base_state_machine_rx(void);

		void inline base_state_machine_tx(void);

		char * print_itf(void);
};





#endif /* PROTOCOL_H */

