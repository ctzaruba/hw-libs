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


// Nove
#include "ProtocolDriverBase.h"




//#define PRTCLDBG_FW

#define	PROT_BASE_BUFFER_SIZE 					((uint32_t) BASE_TRANSACTION_MAX_DATA_LEN + 25)	// Velikost datovych buffer na urovni Base vrstvy.


#define PROT_BASE_SEND_MAX_DATA_LEN				((int16_t) -1)	// Predana data jsou prilis dlouha a Base vrstva je nezvladne prenest - data nebyla prevzata..
#define PROT_BASE_SEND_MUTEX_LOCK_FAILED		((int16_t) -2)	// Neuspech pri zamykani mutexu - data nebyla prevzata..
#define PROT_BASE_SEND_NOT_READY				((int16_t) -3)	// Base odmita data prevzit, ptz je zaneprazdnena odesilanim neceho jineho - data nebyla prevzata.
#define PROT_BASE_SEND_FREE_TIME_SLOT_FIRTS		((int16_t) -4)	// Base by chtela odeslat, ale nepovedlo se ji na sbernici najit volne casove okno - data nebyla prevzata..
#define PROT_BASE_SEND_FREE_TIME_SLOT_SECOND	((int16_t) -5)	// Druha faze overovani volnosti sbernice selhala - data nebyla prevzata.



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





void create_data_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t src_id, const uint8_t* data, uint16_t data_len, uint16_t pckt_cntr, bool is_ack, bool need_ack, int16_t hops_cntr, int16_t transaction_id);
void create_ack_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t src_id, int16_t ack_pckt_num, int16_t hops_cntr, int16_t transaction_id);


//template <class T>
class ProtocolBase {
	public:
		// Konstruktor tridy
		ProtocolBase(ProtocolDriverBase * driver, ItfEnum_TypeDef my_itf){
			PROT_BASE_TRACE("[BASE][%s] constructor\n", print_itf());
			_driver												= driver;
			_my_itf 											= my_itf;
			_transaction_struct									= new TransactionStruct();
			_transaction_struct->pckt_buff_working				= &_transaction_struct->pckt_buff_array[0];
			_transaction_struct->wait_for_ack					= false;
			_transaction_struct->state 							= BASE_STATE_READY;
			_transaction_struct->tx_data.last_valid_pckt_num	= -1;
			_transaction_struct->rx_last_data_pckt_num			= -1;
			_transaction_struct->rx_data_work					= &_transaction_struct->rx_data[0];
			_transaction_struct->rx_data[0].picked_up			= PICKED_UP_STATES_EMPTY;	// Buffery na cista data jsou po startu prazdne.
			_transaction_struct->rx_data[1].picked_up			= PICKED_UP_STATES_EMPTY;	// Buffery na cista data jsou po startu prazdne.

			_transaction_struct->do_shorter_wait = false;

			_monitor_radio_cntr = 0;

			// Seed pro generator random cisel.
			srand(get_chip_seed());

			// Zkontroluju, jestli je datova struktura pcktu velikostne stejna, jako definuje PCKT_SIZE_ALL
			if(sizeof(BasePcktUnionTypeDef) != PCKT_SIZE_ALL){
				PROT_BASE_ERROR("[BASE][%s] invalid pckt size.\n", print_itf());
			}
		};


		/**
		 * Hlavni stavova masina low lvl vrstvy protokolu.
		 */
		void inline state_machine(void){
			base_state_machine_rx();
			base_state_machine_tx();
		}


		/**
		 * Napojeni na HW rozhrani pro prijem/odesilani pcktu.
		 */
		// todo zapracovat obsah teto fce
		/*void attach_bus(T *bus){
			PROT_BASE_TRACE("[BASE][%s] attach_bus\n", print_itf());

			if(bus == NULL){
				PROT_BASE_ERROR("[BASE][%s] attach_bus: NULL\n", print_itf());
			}
			_bus = bus;

			// Init casovych veci
			_driver->get_timeout()->save_last_received_time();	// Aktualizace casu.
			_driver->get_timeout()->save_my_last_received_data_time();
			_driver->get_timeout()->save_my_last_received_ack_time();
			_driver->get_timeout()->save_last_clean_time();
			_transaction_struct->rx_data[0].time = _driver->get_timeout()->read_ms();
			_transaction_struct->rx_data[1].time = _driver->get_timeout()->read_ms();
		}*/

		/**
		 * Navaze do protokolu Short ID daneho zarizeni a s timto ID odesilani pckty.
		 *
		 * @param *ps_short_id 	Pointer na Short ID
		 */
		void attach_my_short_id(DeviceStateStructTypeDef * my_id){
			PROT_BASE_TRACE("[BASE][%s] attach_my_short_id\n", print_itf());

			if(my_id == NULL){
				PROT_BASE_ERROR("[BASE][%s] my_short_id: NULL\n", print_itf());
			}
			_my_id = my_id;								// Prirazeni meho vlastniho Short ID.
		}

		void set_my_short_id(int16_t my_short_id){
			//PROT_BASE_TRACE("[set_my_short_id]\n");
			_my_id->my_short_id = my_short_id;								// Prirazeni meho vlastniho Short ID.
		}
		int16_t get_my_short_id(void){
			PROT_BASE_TRACE("[BASE][%s] get_my_short_id\n", print_itf());
			return _my_id->my_short_id;
		}

#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
		void set_my_state(StateEnum_TypeDef my_state){
			PROT_BASE_TRACE("[BASE][%s] set_my_state=%d\n", print_itf(), (uint8_t)my_state);
			_my_id->state = my_state;								// Prirazeni noveho stavu zarizeni.
		}
		StateEnum_TypeDef get_my_state(void){
			//PROT_BASE_TRACE("[get_my_state]\n");
			return _my_id->state;
		}

		void set_yoda_hash(uint64_t hash){
			PROT_BASE_TRACE("[BASE][%s] set_yoda_hash=0x%08X\n", print_itf(), hash);
			_my_id->yoda_hash = hash;								// Prirazeni nove hodnoty.
		}
		uint64_t get_yoda_hash(void){
			//PROT_BASE_TRACE("[get_my_state]\n");
			return _my_id->yoda_hash;
		}
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
		uint32_t get_my_last_received_data_time(void){
			//PROT_BASE_TRACE("[get_my_radio_address]\n");

			//fixme opravit return
			return 0;	//_driver->get_timeout()->get_my_last_received_data_time();
		}
#endif



		/**
		 * Vraci pointer na buffer pcktu, kam ma teplatovane HW rozhrani sypat prijate pckty.
		 * Funkce slouzici na provazani s jinou tridou, uzivatel by ji nemel pouzivat.
		 */
		ProtocolBasePcktBuff * get_working_buff(void){
			PROT_BASE_TRACE("[BASE][%s] get_working_buff\n", print_itf());
			return _transaction_struct->pckt_buff_working;
		}


		void clear_pckt_buffers(void){
			PROT_BASE_TRACE("[BASE][%s] clear_pckt_buffers\n", print_itf());
			if(_base_mutex.lock(50) == osOK){
				_transaction_struct->pckt_buff_array[0].clear();	// Smaze pouze pcktovy buffer (cele pckty).
				_transaction_struct->pckt_buff_array[1].clear();
				_base_mutex.unlock();
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED -------\n", print_itf());
			}
		}

		/**
		 * Getter na pointer s prijatymi daty (uzivatelska funkce).
		 */
		uint8_t get_rx_data(PureRxDataStructTypeDef ** buff){
			PROT_BASE_TRACE("[BASE][%s] get_rx_data\n", print_itf());

			if(_base_mutex.lock(50) == osOK){
				// Pokud maji oba buffery data pripravena k vyzvednuti, vratim nejdrive ten starsi.
				if((_transaction_struct->rx_data[0].picked_up == PICKED_UP_STATES_DATA_PREPARED) &&
					_transaction_struct->rx_data[1].picked_up == PICKED_UP_STATES_DATA_PREPARED){

					// Najdu si casy naplneny.
					uint32_t t1 = _transaction_struct->rx_data[0].time;
					uint32_t t2 = _transaction_struct->rx_data[1].time;

					PROT_BASE_DEBUG("[BASE][%s][RX][*] Oba rx_data[0/1] plne, vyzvednu ten starsi (%6d, %6d).\n", print_itf(), t1, t2);

					// Cas t1 je starsi, vracim t1.
					if (t1 < t2){
						*buff = &_transaction_struct->rx_data[0];
						//PROT_BASE_DEBUG("[BASE][%s][RX] param=0x%08X, buff=0x%08X\n", print_itf(), *buff, &_transaction_struct->rx_data[0]);
						PROT_BASE_DEBUG("[BASE][%s][RX][*] get_rx_data=0 (__A__)\n", print_itf());
					}else{
						*buff = &_transaction_struct->rx_data[1];
						//PROT_BASE_DEBUG("[BASE][%s][RX] param=0x%08X, buff=0x%08X\n", print_itf(), *buff, &_transaction_struct->rx_data[1]);
						PROT_BASE_DEBUG("[BASE][%s][RX][*] get_rx_data=1 (__B__)\n", print_itf());
					}
					_base_mutex.unlock();
					return 0;
				}

				// Jeden nebo zadny buffer je pripraveny.
				for(uint8_t i = 0; i < 2; i++){
					if(_transaction_struct->rx_data[i].picked_up == PICKED_UP_STATES_DATA_PREPARED){
						*buff = &_transaction_struct->rx_data[i];
						//PROT_BASE_DEBUG("[BASE][%s][RX] param=0x%08X, buff=0x%08X\n", print_itf(), *buff, &_transaction_struct->rx_data[i]);
						PROT_BASE_DEBUG("[BASE][%s][RX][*] get_rx_data = __%d__ (__C__)\n", print_itf(), i);
						_base_mutex.unlock();
						return 0;
					}
				}

				// Nebylo co vyzvedavat.
				*buff = NULL;
				PROT_BASE_DEBUG("[BASE][%s][RX] get_rx_data=NULL\n", print_itf());
				_base_mutex.unlock();
				return 0;
			}else{
				PROT_BASE_ERROR("[BASE][%s]------- _base_mutex - lock FAILED -------\n", print_itf());
				return 1;
			}
		}


		/**
		 * Vraci true, kdyz bylo v danem okamziku mozne zacit vysilat. Jinak false.
		 */
		bool is_ready(void){
			return _driver->is_ready();
			//return true;	//return _driver->get_timeout()->expired_last_received_time(TIMEOUT_BUS_IDLE);
		}



		/**
		 * Posle data na prvek site adresovany svym short id.
		 * Jakmile funkce data prevezme, bude je odesilat a dokud to neposle cele/nebude fail, neprijme nic dalsiho.
		 * Vstupni parametry mohou prestat platit po ukonceni funkce, funkce si data nakopiruje k sobe.
		 *
		 * @return Zaporne hodnoty, kdyz data byla odmitnuta. Kladne hodnoty vcetne nuly jsou v poradku (je to TID transakce).
		 */
		int16_t send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack, int16_t tx_id){
			PROT_BASE_TRACE("[BASE][%s] send_data\n", print_itf());

			if(_base_mutex.lock(50) == osOK){
				if(data_len > BASE_TRANSACTION_MAX_DATA_LEN){
					_base_mutex.unlock();
					PROT_BASE_ERROR("[BASE][%s] send_data: max data length exceed (%d, max=%d)\n", print_itf(), data_len, BASE_TRANSACTION_MAX_DATA_LEN );
					return PROT_BASE_SEND_MAX_DATA_LEN;
				}

				// Je base vrstva pripravena vysilat? Ne, prave vysila a nebo prijma.
				if(_transaction_struct->state != BASE_STATE_READY){
					PROT_BASE_INFO("[BASE][%s] Base not ready (%d)\n", print_itf(), _transaction_struct->state);
					_base_mutex.unlock();
					return PROT_BASE_SEND_NOT_READY;
				}

				// Pokud jde o druhou a dalsi transakci v prenosu, zkrati mcekaci cas. Jednotransakcni prenos vzdy ceka bezny cas.
				uint32_t waiting = (_transaction_struct->do_shorter_wait && multiple) ? TIMEOUT_BUS_IDLE_SHORT : TIMEOUT_BUS_IDLE;
				//BUSDBG("[BASE][%s] send_data: multiple=%d, do_shorter=%d, waiting=%d\n", multiple, _transaction_struct->do_shorter_wait, waiting);


				PROT_BASE_DEBUG("[BASE][%s] A: last_recived=%d, my_last=%d, now=%d, waiting=%d\n", print_itf(), _driver->get_timeout()->get_last_received_time(), _driver->get_timeout()->get_my_last_received_data_time(),  _driver->get_timeout()->read_ms(), waiting);
				// Ma volno i HW rozhrani? Tj. po urcitou dobu neprisla zadna data
				if (_driver->get_timeout()->expired_last_received_time(waiting) == false){
					if(_driver->get_timeout()->expired_my_last_received_data_time(waiting) == false){
						PROT_BASE_INFO("[BASE][%s] Sending data (A).\n", print_itf());	// poslat
						__NOP();
					}else {
						// fixme rady byla jednoducha konstrukc ebez dalsiho cekani - vlivem castych rozbitych packetu na sbernici jsem toto pripsal.
						uint8_t z = 0;
						while((_driver->get_timeout()->expired_my_last_received_data_time(waiting) == false) && (z < (waiting + 1))){
							Thread::wait(1);
							z++;
							PROT_BASE_INFO("*");
						}
						PROT_BASE_DEBUG("[BASE][%s] B: last_recived=%d, my_last=%d, now=%d, waiting=%d\n", print_itf(), _driver->get_timeout()->get_last_received_time(), _driver->get_timeout()->get_my_last_received_data_time(),  _driver->get_timeout()->read_ms(), waiting);

						if(_driver->get_timeout()->expired_my_last_received_data_time(waiting) == false){
							PROT_BASE_DEBUG("[BASE][%s] return (B), z=%d\n", print_itf(), z);	// Neposlu nic.
							_base_mutex.unlock();
							return PROT_BASE_SEND_FREE_TIME_SLOT_FIRTS;
						}
						PROT_BASE_INFO("[BASE][%s] Sending data (C).\n", print_itf());	// poslat
					}
				}
				// Pockam nahodny cas.
				Thread::wait(rand() % 20);

				// Znovu kouknu, jestli je HW volny.
				if (_driver->get_timeout()->expired_last_received_time(waiting) == false){
					if(_driver->get_timeout()->expired_my_last_received_data_time(waiting) == false){
						PROT_BASE_INFO("[BASE][%s] Sending data (D).\n", print_itf());	// poslat
						__NOP();
					}else {
						PROT_BASE_DEBUG("[BASE][%s] return (E)\n", print_itf());	// Neposlu nic.
						_base_mutex.unlock();
						return PROT_BASE_SEND_FREE_TIME_SLOT_SECOND;
					}
				}


				// Posila data slozena z N transakci? Pak budu chtit po (!) prvni transakci cekat krasi cas.
				if(multiple && (_transaction_struct->do_shorter_wait == false)){
					_transaction_struct->do_shorter_wait = true;	// Od druhe (!) transakce cekej kratsi cas.
				} else if(!(_transaction_struct->do_shorter_wait && multiple)){
					_transaction_struct->do_shorter_wait = false;	// Po prenosu slozeneho z N transakci se ma vysilat N=1 a proto cas bude normalni.
				}

				// Splneny podminky volnosti sbernici, udelam si kopii dat a zahaim vysilani.
				memcpy(_transaction_struct->tx_data.data, data, data_len);
				_transaction_struct->tx_data.data_len = data_len;
				_transaction_struct->tx_data.dest_short_id = dest_short_id;
				_transaction_struct->tx_data.need_ack = need_ack;
				_transaction_struct->tx_data.last_valid_pckt_num = -1;

				_transaction_struct->tx_data.pckt_repeat_cntr = 0;					// Vynuluju citac opakovani pcktu pri chybe.
				_transaction_struct->tx_data.tid = tx_id;							//FIXME  rand() % 4096;					// Na ID transakce mam 12b.
				_transaction_struct->wait_for_ack = false;							// Nez vyslu prvni pckt, necekam na ACK.
				_driver->get_timeout()->save_my_last_received_ack_time();		// Zacnu odted merit cas.
				_transaction_struct->state = BASE_STATE_BUSY_TX;					// Jsem ve stavu vysilani.
				_base_mutex.unlock();
				PROT_BASE_INFO("[BASE][%s] >>> BUSY Tx 1\n", print_itf());
				return _transaction_struct->tx_data.tid;							// Vracim id transakce (vzdy kladne cislo).
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED 1 -------\n", print_itf());
				return PROT_BASE_SEND_MUTEX_LOCK_FAILED;
			}

		}

		/*
		 * CALLBACKS
		 */
		// presunout pak do c++
		void attach_base_callback_rx_finished(void (*function)(PureRxDataStructTypeDef*)) {
			base_callback_rx_finished.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_rx_finished(Tloc *object, void (Tloc::*member)(PureRxDataStructTypeDef *)) {
			base_callback_rx_finished.attach(object, member);
		}

		// presunout pak do c++
		void attach_base_callback_tx_finished(void (*function)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_finished.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_tx_finished(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_finished.attach(object, member);
		}

		// presunout pak do c++
		void attach_base_callback_overflow(void (*function)(void)) {
			base_callback_overflow.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
			base_callback_overflow.attach(object, member);
		}

		// presunout pak do c++
		void attach_base_callback_tx_failed(void (*function)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_failed.attach(function);
		}

		template<typename Tloc>
		void attach_base_callback_tx_failed(Tloc *object, void (Tloc::*member)(const PureTxDataStructTypeDef *)) {
			base_callback_tx_failed.attach(object, member);
		}


#if defined(TARGET_BYZANCE_YODAG2)
		uint32_t get_monitor_radio_cntr(void){
			return _monitor_radio_cntr;
		}

		void set_monitor_radio_cntr(uint32_t cntr){
			_monitor_radio_cntr = cntr;
		}
#endif



		TransactionStructTypeDef 							*_transaction_struct = NULL;

	protected:
	//T 													*_bus = NULL;
		//TransactionStructTypeDef 						*_transaction_struct = NULL;  // fixme vratit na protected

		ProtocolDriverBase									* _driver;
		ItfEnum_TypeDef										_my_itf;						// pouze pro potreby debugu
		DeviceStateStructTypeDef 							* _my_id = NULL;			// Pointer na moje vlastni short ID (prijimam pckty s timto ID)
		uint32_t											_monitor_radio_cntr;	// Zaznamenavai aktivity  pro monitoring obsazenosti adresy bezdratu.
		Mutex												_base_mutex;

		int32_t			first_pckt_time;
		int16_t			first_pckt_tid;
		int16_t			last_pckt_tid;
		uint16_t		last_pckt_cntr;


		Callback<void(PureRxDataStructTypeDef *)> 			base_callback_rx_finished;	// Tady je potreba hrabat na flag vyzvednuti dat.
		Callback<void(const PureTxDataStructTypeDef *)> 	base_callback_tx_finished;
	    Callback<void(void)> 								base_callback_overflow;
	    Callback<void(const PureTxDataStructTypeDef *)> 	base_callback_tx_failed;	// Rozhodne nechci, aby se do toho pres callback hrabalo.


		/**
		 * Nastavi na jeden ze dvou bufferu pro cista prijimana data.
		 */
		void set_rx_data_buff(uint8_t i){
			PROT_BASE_TRACE("[BASE][%s] set_rx_data_buff\n", print_itf());

			if(_base_mutex.lock(50) == osOK){
				switch(i){
					case 0:
						_transaction_struct->rx_data_work 				= &_transaction_struct->rx_data[0];
						break;
					case 1:
						_transaction_struct->rx_data_work 				= &_transaction_struct->rx_data[1];
						break;
					default:
						PROT_BASE_ERROR("[BASE][%s][RX] set_rx_data_buff - invalid = %d.\n\n", print_itf(), i);
				}
				_base_mutex.unlock();
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED 2 -------\n", print_itf());
			}
		}

		/**
		 * Aktualne pouzivana struktura.
		 */
		uint8_t get_rx_data_buff_activ(void){
			PROT_BASE_TRACE("[BASE][%s] get_rx_data_buff_activ\n", print_itf());

			if(_base_mutex.lock(50) == osOK){
				if(_transaction_struct->rx_data_work == &_transaction_struct->rx_data[0]){
					_base_mutex.unlock();
					return 0;
				}else if(_transaction_struct->rx_data_work == &_transaction_struct->rx_data[1]){
					_base_mutex.unlock();
					return 1;
				}else{
					_base_mutex.unlock();
					PROT_BASE_ERROR("[BASE][%s][RX] get_rx_data_buff - ERROR.\n\n", print_itf());
					return 255;
				}
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED 3 -------\n", print_itf());
				return 0;
			}
		}



		/**
		 * Prohodi oba datove buffery na prijata data mezi sebou.
		 */
		void switch_rx_data_buff(void){
			PROT_BASE_TRACE("[BASE][%s] switch_rx_data_buff\n", print_itf());

			if(_base_mutex.lock(50) == osOK){
				if(get_rx_data_buff_activ() == 0){
					set_rx_data_buff(1);
				}else{
					set_rx_data_buff(0);
				}
				_base_mutex.unlock();
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED 4 -------\n", print_itf());
			}
		}

		/**
		 * Vycisti aktualni pracovni buffer na prijata data (buffer s cistymi daty vyseparovanymi z pcktu), oznaci ho za prazdny.
		 */
		void clear_rx_data_buff_work(void){
			PROT_BASE_TRACE("[BASE][%s][RX][*] clear_rx_data_buff_work (%d->0), active = __%d__\n", print_itf(), _transaction_struct->rx_data_work->data_buff_filled, get_rx_data_buff_activ());

			if(_base_mutex.lock(50) == osOK){
				_transaction_struct->rx_data_work->data_buff_filled = 0;
				_transaction_struct->rx_data_work->picked_up = PICKED_UP_STATES_EMPTY;
				_transaction_struct->rx_last_data_pckt_num = -1;
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED 4 -------\n", print_itf());
			}
		}

		/**
		 * Prepise datovou cast packetu do Rx bufferu. Ktery buffer to je je dano hodnotou ve 'work' pointerech.
		 */
		void pick_up_pure_data(const BasePcktUnionTypeDef * pPckt, uint16_t real_data_len){
			PROT_BASE_TRACE("[BASE][%s] pick_up_pure_data\n", print_itf());

			if(_base_mutex.lock(50) == osOK){
				if(_transaction_struct->rx_data_work == NULL){
					PROT_BASE_DEBUG("[BASE][%s] work=NULL\n", print_itf());
				}
				if(pPckt == NULL){
					PROT_BASE_DEBUG("[BASE][%s] pckt=NULL\n", print_itf());
				}

				memcpy((void *)&_transaction_struct->rx_data_work->data[_transaction_struct->rx_data_work->data_buff_filled], (const void*)pPckt->pckt.data, real_data_len); // Prekopiruju cista data.
				_transaction_struct->rx_data_work->data_buff_filled += real_data_len;	// Inkrementuju si citac v Rx bufferu dat.
				_base_mutex.unlock();
			}else{
				PROT_BASE_ERROR("[BASE][%s] ------- _base_mutex - lock FAILED 4 -------\n", print_itf());
			}
		}

		/**********************************************************
		 *   ____  __  __
		 *	|  _ \ \ \/ /
		 *	| |_) | \  /		NEW			NEW			NEW
		 *	|  _ <  /  \		NEW			NEW			NEW
		 *	|_| \_\/_/\_\
		 *
		 * Rx state machine proces pro obsluhu funkci uartu.
		 **********************************************************/
		void inline base_state_machine_rx(void){
			ProtocolBasePcktBuff	*loc_rx_pckt_buff;
			BasePcktUnionTypeDef	loc_tx_pckt, *loc_rx_pckt;


			// Smazani packetoveho bufferu po delsi dobe necinnosti. Vymaze zbytky po kouscich dat, ktere netvori uceleny pckt.
			if (_driver->get_timeout()->expired_last_clean_time(TIMEOUT_RX_CLEAR_BUFF)){
				_driver->get_timeout()->save_last_clean_time();	// Update casu, abych nemazal cyklicky v kazdem beu teto fce.

				_transaction_struct->pckt_buff_working->clear();	// Smaze pouze pcktovy buffer (cele pckty).
				_driver->clear_working_pckt();				// Smaze i pracovni pckt a nove prijaty znak bude prvni v pcktu.
			}



			// reseni uvaznuti
			//first_pckt_time = _driver->get_timeout()->read_ms();
			//first_pckt_tid = _transaction_struct->rx_data_work->tid ;

			int32_t temp_time = _driver->get_timeout()->read_ms();
			if((timeout_expired(temp_time, first_pckt_time, 80) && (_transaction_struct->state == BASE_STATE_BUSY_RX))){

				if((!(last_pckt_cntr > 0)) && (first_pckt_tid == last_pckt_tid)){

					_transaction_struct->state = BASE_STATE_READY;	// Nastavim si status.
					PROT_BASE_INFO("[BASE][%s] >>> UMELE UKONCENI NIN_READY STAVU (TID=%d, time=%d/%d)\n", print_itf(), first_pckt_tid, temp_time, first_pckt_time);
					PROT_BASE_INFO("[BASE][%s] >>> Ready 30\n", print_itf());
				}
			}




			// Pockam si, az HW rozhrani dokonci zapis jednoho pcktu.
			uint8_t i = 0;
			while(_transaction_struct->pckt_buff_working->is_busy() == true){
				if(i > 50){
					PROT_BASE_ERROR("[BASE][%s] Uvaznuti 1.\n\n\n", print_itf());
				}
				Thread::wait(1);
				i++;
			}

			// Vezmu nepouzivany (pripraveny) buffer - ISR maka s buff 0, tak ja zde pracuju s 1 (a naopak)
			if(_transaction_struct->pckt_buff_working == &_transaction_struct->pckt_buff_array[0]) {
				loc_rx_pckt_buff = &_transaction_struct->pckt_buff_array[1];
			}else{
				loc_rx_pckt_buff = &_transaction_struct->pckt_buff_array[0];
			}



			//Kontrola, jestli se mi pckt buffery spravne prehazuji.
			/*PROT_BASE_DEBUG("pckt_buff_work=0x%08X,    ", _transaction_struct->pckt_buff_working);
			PROT_BASE_DEBUG("pckt_buff_0=0x%08X,     ", &_transaction_struct->pckt_buff_array[0]);
			PROT_BASE_DEBUG("pckt_buff_1=0x%08X,     ", &_transaction_struct->pckt_buff_array[1]);
			PROT_BASE_DEBUG("proc=0x%08X\n", loc_rx_pckt_buff);*/



			// ###########################################################################
			// ### Projedu si vsechny Rx packety (je jich <= N).
			// ###########################################################################
			for(uint8_t i = 0; i < loc_rx_pckt_buff->get_used_cnt() ;i++){
				PROT_BASE_INFO("[BASE][%s] -------\n[RX] Zpracovavam pckt #%d/%d:\n", print_itf(), i, loc_rx_pckt_buff->get_used_cnt());

				// Vezmu si pointer na zpracovavany pckt.
				loc_rx_pckt = loc_rx_pckt_buff->get(i);

				// Zkontroluji platnost CRC
				if(is_crc_valid(loc_rx_pckt) == 0){
					PROT_BASE_WARNING("[BASE][%s][RX] Poruseny pckt, continue\n", print_itf());
					for (int k = 0; k < 32; k++) {
						PROT_BASE_INFO("%c,", loc_rx_pckt->all[k]);
					}
					PROT_BASE_INFO("\n");
					for (int k = 0; k < 32; k++) {
						PROT_BASE_INFO("%02X,", loc_rx_pckt->all[k]);
					}
					PROT_BASE_INFO("\n");
					continue;	// Tento je vadny, pokracuju dalsim.
				}

				PROT_BASE_INFO("[BASE][%s][RX][!] PCKT: SrcID=0x%03X, DestID=0x%03X, MyID=0x%03X, PcktCntr=%03d, PcktLen=%d, TID=%d, need ACK=%d\n", print_itf(), loc_rx_pckt->pckt.bSrcID, loc_rx_pckt->pckt.bDestID, _my_id->my_short_id, get_pckt_cntr(loc_rx_pckt), get_pckt_length(loc_rx_pckt), get_pckt_tid(loc_rx_pckt), get_pckt_need_ack(loc_rx_pckt));

#if defined(TARGET_BYZANCE_YODAG2)
				// Inkrementuju _monitor_radio_cntr pro vyber adresy prenosu na bezdratu.
				_monitor_radio_cntr++;
#endif

				// Kontrola, jestli DestinationID v pcktu odpovida memu ID. Pokud neodpovida, pckt neni pro me.
				if((get_pckt_dest_id(loc_rx_pckt) != _my_id->my_short_id) && (get_pckt_dest_id(loc_rx_pckt) != SHORT_ID_BROADCAST)){
					PROT_BASE_DEBUG("[BASE][%s][RX] myID=0x%03X, DestID=0x%03X - tento data pckt neni muj (waitForAck=%d).\n", print_itf(), _my_id->my_short_id, get_pckt_dest_id(loc_rx_pckt), _transaction_struct->wait_for_ack);
					continue;
				}

				//////////////////////////////////////////////////////////////////////////////////////////////
				// Jsem v rezimu Tx? (tzn. tato instance vysila data a prijima ACK) Zpracovavam prichozi ACK.
				//////////////////////////////////////////////////////////////////////////////////////////////
				if(_transaction_struct->state == BASE_STATE_BUSY_TX){
					PROT_BASE_DEBUG("[BASE][%s][RX] BASE_STATE_BUSY_TX (my tx TID=%03d, get TID=%03d, last=%03d)\n", print_itf(), _transaction_struct->tx_data.tid, get_pckt_tid(loc_rx_pckt), _transaction_struct->tid_last);
					int16_t pom = get_ackt_pckt_num(loc_rx_pckt);

					// Je to ACK pckt? Ano..
					if(pom >= 0){
						PROT_BASE_INFO("[BASE][%s][RX] >>>> Je to ACK #%d <<<<\n", print_itf(), pom);

						// Muze to byt sice muj pckt, ale patri do teto transakce? Neni to neco zbloudileho?
						if((_transaction_struct->tx_data.tid != get_pckt_tid(loc_rx_pckt)) && (_transaction_struct->tid_last != get_pckt_tid(loc_rx_pckt))){
							PROT_BASE_INFO("[BASE][%s][RX] ACK - Packet TID nesedi, zahazuji (get=%03d, expected=%03d, last=%03d)\n", print_itf(), get_pckt_tid(loc_rx_pckt), _transaction_struct->rx_data_work->tid, _transaction_struct->tid_last);
							continue;
						}

						if(_transaction_struct->wait_for_ack == true){
							PROT_BASE_DEBUG("[BASE][%s][RX]Zpracuju ACK.\n", print_itf())
							_transaction_struct->tx_data.last_valid_pckt_num = pom;


							// Byl to posledni pckt?
							if(_transaction_struct->tx_data.last_valid_pckt_num == (get_pckt_cnt_all(_transaction_struct->tx_data.data_len) - 1)){
								PROT_BASE_INFO("[BASE][%s][RX] Toto byl posledni pckt: callback tx_finished (TID now=%03d, last=%03d).\n", print_itf(), _transaction_struct->tx_data.tid,_transaction_struct->tid_last);
								PROT_BASE_TRACE("[BASE][%s] Tx finished callback\n", print_itf());

								_transaction_struct->tid_last = _transaction_struct->tx_data.tid;	// Poznamenam si TID posledni uspesne transakce
								if(base_callback_tx_finished){
									base_callback_tx_finished.call(&_transaction_struct->tx_data);
								}

								PROT_BASE_INFO("[BASE][%s] >>> Ready 2\n", print_itf());
								_transaction_struct->state = BASE_STATE_READY;						// Prechazim do klidoveho stavu.
								continue;
							}

							_driver->get_timeout()->save_my_last_received_ack_time();	// Ulozim cas posledniho prijmu MEHO ACK pcktu.
							_transaction_struct->tx_data.pckt_repeat_cntr = 0;				// Vynuluju citac opakovani pcktu pri chybe.
							_transaction_struct->wait_for_ack = false;
							continue;
						}else{
							PROT_BASE_INFO("[BASE][%s][RX] ACK jsem necekal, zahodim ho.\n", print_itf());
							continue;
						}
					}else{
						PROT_BASE_INFO("[BASE][%s][RX] Data pckt->ZAHAZUJU (jsem v RX, chci jen ACK).\n", print_itf());
						continue;	// Kdyz vysilam, jedine co prijimam jsou ACK packety. Ostatni je bordel.
					}
				}


				//////////////////////////////////////////////////////////////////////////////////////////////
				// Jsem v rezimu prijmu nebo mam dokonce volno?
				//////////////////////////////////////////////////////////////////////////////////////////////
				if((_transaction_struct->state == BASE_STATE_BUSY_RX) || (_transaction_struct->state == BASE_STATE_READY)){
					PROT_BASE_INFO("[BASE][%s][RX] BASE_STATE_BUSY_RX.\n", print_itf());

					// Uz jsem ve stavu, ze prijmam a proto beru jen pckty se zajimavym SRC ID.
					/*if((_transaction_struct->state == BASE_STATE_BUSY_RX) && (_transaction_struct->rx_data_work->src_short_id != get_pckt_src_id(loc_rx_pckt))){
						BUSDBG("[RX] Neplatne SRC ID, get=0x%03X, ocekavano=0x%03X.\n", get_pckt_src_id(loc_rx_pckt), _transaction_struct->rx_data_work->src_short_id);
						continue;
					}*/
					if((get_pckt_cntr(loc_rx_pckt) != 0) && (_transaction_struct->rx_data_work->src_short_id != get_pckt_src_id(loc_rx_pckt))){
						PROT_BASE_DEBUG("[BASE][%s][RX] Neplatne SRC ID, get=0x%03X, ocekavano=0x%03X.\n", print_itf(), get_pckt_src_id(loc_rx_pckt), _transaction_struct->rx_data_work->src_short_id);
						continue;
					}

					if(is_pckt_ack(loc_rx_pckt)){
						PROT_BASE_WARNING("[BASE][%s][RX] Prislo ACK a ja ACK generuju, ptz prijmam data. Zahodit pckt. (TID=%d, src_id=0x%03X, dst_id=0x%03X).\n", print_itf(), get_pckt_tid(loc_rx_pckt), get_pckt_src_id(loc_rx_pckt), get_pckt_dest_id(loc_rx_pckt));
						continue;
					}
					int16_t iPom = get_pckt_cntr(loc_rx_pckt);


					/*if((_transaction_struct->state != BASE_STATE_READY) && (iPom == 0)){
						PROT_BASE_ERROR("[BASE][%s][RX] Nejsem ready (%d) a prisel NULTY pckt, zahazuju ho.\n\n", print_itf(), _transaction_struct->state);
						Thread::wait(20);
						wait_ms(20);
						continue;
					}*/
					// Jsem ready a je toto PRVNI packet? Pak zahajim prijem.

					//if((_transaction_struct->state == BASE_STATE_READY) && (iPom == 0)){
					// fixme: zruseni podminky s kontrolou _transaction_struct->state tady a o podminku vyse
					// zapricini, ze nove prenos dokaze prerusit stavajici prenos.
					// Kontrolu jsem zrusil, ptz nekdy to zustavala viset ve stavu, ze se nic neposilalo a stejne jsem nebyl ready
					if((iPom == 0)){
						PROT_BASE_INFO("[BASE][%s][RX] Toto byl PRVNI pckt (pickedup=%d, time=%d, TID=%03d, last TID=%03d).\n", print_itf(), _transaction_struct->rx_data_work->picked_up, _transaction_struct->rx_data_work->time, get_pckt_tid(loc_rx_pckt), _transaction_struct->tid_last);
						_transaction_struct->state = BASE_STATE_BUSY_RX;	// Nastavim si status.
						PROT_BASE_INFO("[BASE][%s] >>> BUSY Rx 3\n", print_itf());

						// Zde makam uz s prohozenym bufferem (data jedne transakce) a ten by mel byt prazdny (jiz vyzvednuty), kontrola.
						// Prehozeni bufferu se deje po dokonceni prijmu posledni transakce.
						if (_transaction_struct->rx_data_work->picked_up == PICKED_UP_STATES_DATA_PREPARED){
							PROT_BASE_ERROR("[BASE][%s][RX] Working buffer overflow.\n", print_itf());
							PROT_BASE_ERROR("[BASE][%s] Toto je kriticka chyba, ktera nesmi nastat.\n\n", print_itf());
							if(base_callback_overflow){
								base_callback_overflow.call();
							}
						}

						// Procistim si buffer pred pristim pouzitim - buffer s cistymi daty vyseparovanymi z pcktu (data jedne transakce).
						// Pokud minula data nebyla vyzvednuta, zavola se callback vyse a stara data se zahodi.
						clear_rx_data_buff_work();

						// Novy stav prijimaciho bufferu - buffer jsem zacal pouzivat, nesahat na neho z vnejsku.
						_transaction_struct->rx_data_work->picked_up = PICKED_UP_STATES_BUSY;

						// Ulozim si s kym jsem zacal komunikovat.
						_transaction_struct->rx_data_work->src_short_id = get_pckt_src_id(loc_rx_pckt);

						// Ulozim si i ID transakce (TID).
						_transaction_struct->rx_data_work->tid = get_pckt_tid(loc_rx_pckt);


						first_pckt_time = _driver->get_timeout()->read_ms();
						first_pckt_tid = _transaction_struct->rx_data_work->tid ;
						PROT_BASE_INFO("[BASE][%s] first_pckt_time=%d, first_pckt_tid=%d\n", print_itf(), first_pckt_time, first_pckt_tid);
					}

					_driver->get_timeout()->save_my_last_received_data_time();	// Ulozim cas posledniho prijmu MEHO data pcktu.

					// Muze to byt sice muj pckt, ale patri do teto transakce? Neni to neco zbloudileho?
					if(_transaction_struct->rx_data_work->tid != get_pckt_tid(loc_rx_pckt)){
						PROT_BASE_DEBUG("[BASE][%s][RX] Packet transaction ID nesedi, zahodim (get=%d, expected=%d)\n", print_itf(), get_pckt_tid(loc_rx_pckt), _transaction_struct->rx_data_work->tid);
						continue;
					}



					last_pckt_tid = get_pckt_tid(loc_rx_pckt);
					last_pckt_cntr = get_pckt_cntr(loc_rx_pckt);



					bool send_ack = false;
					// Overim, jestli prijmam ocekavany pckt (tzn. mam prijmuto 0 az 5 a ted cekam 6, nemuzu prijmout 7, 8, atp.)
					if(!((iPom == (_transaction_struct->rx_last_data_pckt_num + 1)))){
						PROT_BASE_DEBUG("[BASE][%s][RX] Received DATA - ZAHAZUJI (cekam %d, dostal jsem %d).\n", print_itf(), _transaction_struct->rx_last_data_pckt_num  + 1, iPom);

						// Pckty s nizsim cislem (starsi) potvrdim, aby mi odesilatel poslal dalsi. U ostatnich mlcim a odesilatel mi pak posle starsi pckt.
						if((_transaction_struct->rx_last_data_pckt_num + 1) > iPom){
							// Poslu ACK pokud je vyzadovano.
							if(get_pckt_need_ack(loc_rx_pckt)){
								PROT_BASE_DEBUG("[RX] Posilam vyrovnavaci ACK #%d.\n", iPom);
								create_ack_pckt(&loc_tx_pckt, _transaction_struct->rx_data_work->src_short_id, _my_id->my_short_id, (uint32_t)iPom, 0, _transaction_struct->rx_data_work->tid);

								//send_ack = true;
								if(_driver->send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL) != 0){
									PROT_BASE_WARNING("[BASE][%s][RX][ERR] vyrovnavaci ACK send_pckt() failed A\n", print_itf());
								}
							}
						}else{
							PROT_BASE_WARNING("[BASE][%s][RX] Prilis novy ACK #%d.\n", print_itf(), iPom);
						}
						continue;
					}
					PROT_BASE_INFO("[BASE][%s][RX] >>>> Received DATA pck num %d <<<<\n", print_itf(), iPom);

					// Vsechno v pohode, ulozim si cislo pcktu.
					_transaction_struct->rx_last_data_pckt_num = iPom;

					// Poslu ACK pokud je vyzadovano.
					if(get_pckt_need_ack(loc_rx_pckt)){
						create_ack_pckt(&loc_tx_pckt, _transaction_struct->rx_data_work->src_short_id, _my_id->my_short_id, (uint32_t)_transaction_struct->rx_last_data_pckt_num, 0, _transaction_struct->rx_data_work->tid);
						send_ack = true;	// Flag pro odeslani packetu.
					}

					// Je aktualne prijaty packet ten POSLEDNI z celych dat? Ano, je posledni.. (-1 ptz pckty cisluju od 0 a v pcktu je jejich pocet)
					bool last_pckt = _transaction_struct->rx_last_data_pckt_num == (get_pckt_cnt_all(loc_rx_pckt) - 1);
					int16_t data_part_len;
					if(last_pckt){
						PROT_BASE_INFO("[BASE][%s][RX] POSLEDNI PCKT: pckt_len=%d, ", print_itf(), get_pckt_length(loc_rx_pckt));
						PROT_BASE_DEBUG("pckt_cnt_all=%d, ", get_pckt_cnt_all(loc_rx_pckt));
						PROT_BASE_DEBUG("za_minusem=%d\n", (get_pckt_cnt_all(loc_rx_pckt) - 1)*PCKT_SIZE_DATA);

						data_part_len = get_pckt_length(loc_rx_pckt) - (get_pckt_cnt_all(loc_rx_pckt) - 1)*PCKT_SIZE_DATA; // Spocitam si, kolik bytu v poslednim packetu je opravdu datovych.
					}else{
						data_part_len = PCKT_SIZE_DATA;	// Datovy packet je plne obsazeny.
					}

					// Vyzvednu si cista data z packetu a ulozim.
					PROT_BASE_DEBUG("[BASE][%s][RX] Data picked up (%dBytes).\n", print_itf(), data_part_len);
					pick_up_pure_data(loc_rx_pckt, data_part_len);

					// Pro posledni pckt ukoncim celou transakci.
					if(last_pckt){
						PROT_BASE_DEBUG("[BASE][%s][RX] Koncim transakci - rx_finished_callback.\n", print_itf());

						// Doplnim o ukoncujici informace do bufferu cistych dat (je v nem jedna cela transakce).
						_transaction_struct->rx_data_work->picked_up = PICKED_UP_STATES_DATA_PREPARED;	// Nova data pripravena k vyzvednuti.
						_transaction_struct->rx_data_work->time = _driver->get_timeout()->read_ms();

						switch_rx_data_buff();								// Prohodim buffery cistych dat, pristi prijem je do druheho bufferu.
						_transaction_struct->rx_last_data_pckt_num	= -1;	// Reinit na vychozi hodnotu.

						// Vyzvednu posledni data a predam je v callbacku
						PureRxDataStructTypeDef * temp = NULL;
						get_rx_data(&temp);
						if(temp == NULL){
							PROT_BASE_TRACE("[BASE][%s][RX] addr=0x%08X, temp je null\n", print_itf(), temp);
						}else{
							PROT_BASE_TRACE("[BASE][%s][RX] addr=0x%08X, neni null, len=%d\n", print_itf(), temp, temp->data_buff_filled);

						}
						PROT_BASE_TRACE("[BASE][%s] Rx finished callback\n", print_itf());
						if(base_callback_rx_finished){
							base_callback_rx_finished.call(temp);
						}


						if(send_ack){
							if(_driver->send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL) != 0){
								PROT_BASE_WARNING("[BASE][%s][RX][ERR] vyrovnavaci ACK send_pckt() failed A\n", print_itf());
							}
							send_ack = false;	// Flag pro odeslani packetu.
						}

						PROT_BASE_INFO("[BASE][%s] >>> Ready 4\n", print_itf());
						_transaction_struct->state = BASE_STATE_READY;		// Prechazim do klidoveho stavu.

						continue;
					}

					// Vyhodnoce flagu pro odeslani packetu.
					if(send_ack){
						if(_driver->send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL) != 0){
							PROT_BASE_WARNING("[BASE][%s][RX][ERR] vyrovnavaci ACK send_pckt() failed A\n", print_itf());
						}
						send_ack = false;
					}

				}
			}	// end for loop



			// Smazu obsah aktualne zpracovaneho packet bufferu.
			loc_rx_pckt_buff->clear();


			// Pockam si, az HW rozhrani dokonci zapis jednoho pcktu.
			i = 0;
			while(_transaction_struct->pckt_buff_working->is_busy() == true){
				if(i > 50){
					PROT_BASE_ERROR("[BASE][%s] Uvaznuti 2.\n\n\n", print_itf());
				}
				i++;
				Thread::wait(1);
			}
			// Prehodim buffery - ISR maka s buff 0, tak ja zde pracuju s 1 (a naopak)
			if(_transaction_struct->pckt_buff_working == &_transaction_struct->pckt_buff_array[0]) {
				_transaction_struct->pckt_buff_working = &_transaction_struct->pckt_buff_array[1];
			}else{
				_transaction_struct->pckt_buff_working = &_transaction_struct->pckt_buff_array[0];
			}
		}






		/**********************************************************
		 *
		 * ########    ##  ##
		 *    ##        ####
		 *    ##         ##
		 *    ##        ####
		 *    ##       ##  ##
		 *
		 * State machine - odesilani packetu z MCU
		 **********************************************************/
		void inline base_state_machine_tx(void){
			BasePcktUnionTypeDef		loc_tx_pckt;
			bool						timeout;


			if(_transaction_struct->state == BASE_STATE_BUSY_TX){
				// Zkontroluju timeout
				timeout = _driver->get_timeout()->expired_my_last_received_ack_time(TIMEOUT_TX_REPEAT_DELAY);

				// Pokud cekam na ACK, neodesilam dalsi pckty.
				if((_transaction_struct->wait_for_ack)){
					// Timeout nevyprsel, tak vyskocim. Jinak budu posilat pckt znovu.
					if((timeout == false)){
						return;		// Vyskakuju z funkce.
					}


					// Muzu zkusit jeste znovu vyslat pckt, na ktery mi nedoslo ACK?
					if(_transaction_struct->tx_data.pckt_repeat_cntr < TIMEOUT_ATTEMPT_CNT){
						// S danou konstantou budu opakovat vysilani PCKTu
						timeout = _driver->get_timeout()->expired_my_last_received_ack_time(TIMEOUT_TX_REPEAT_DELAY + _transaction_struct->tx_data.pckt_repeat_cntr * TIMEOUT_TX_REPEAT_PERIOD);

						// Jeste nenadesel cas zopakovat vyslani.
						if(timeout == false){
							return;		// Vyskakuju z funkce.
						}else{
							PROT_BASE_WARNING("[BASE][%s][TX] Zopakuj vysilani pcktu %d/%d (last ok #%d).\n", print_itf(), _transaction_struct->tx_data.pckt_repeat_cntr, TIMEOUT_ATTEMPT_CNT, _transaction_struct->tx_data.last_valid_pckt_num);

							// Zvysim pocet opakovani a dole znovu vyslu.
							_transaction_struct->tx_data.pckt_repeat_cntr++;
						}
					}else{
						PROT_BASE_ERROR("[BASE][%s] Tx failed callback\n", print_itf());
						if(base_callback_tx_failed){
							base_callback_tx_failed.call(&_transaction_struct->tx_data);
						}

						PROT_BASE_INFO("[BASE][%s] >>> Ready 5\n", print_itf());
						_transaction_struct->state = BASE_STATE_READY;							// Prechazim do klidoveho stavu.
						_transaction_struct->rx_data_work->picked_up = PICKED_UP_STATES_EMPTY;	// Prenos selhal, data v buffer zneplatnim.
						return;		// Vyskakuju z funkce.
					}
				}

				// Vytvorim dalsi pckt a poslu ho.
				create_data_pckt(&loc_tx_pckt, _transaction_struct->tx_data.dest_short_id, _my_id->my_short_id, &_transaction_struct->tx_data.data[(_transaction_struct->tx_data.last_valid_pckt_num + 1) * PCKT_SIZE_DATA], _transaction_struct->tx_data.data_len, _transaction_struct->tx_data.last_valid_pckt_num + 1, false, _transaction_struct->tx_data.need_ack, 0, _transaction_struct->tx_data.tid);
				if(_driver->send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL) != 0){
					PROT_BASE_WARNING("[BASE][%s]TX][ERR] send_pckt() failed C\n", print_itf());
				}

				if(_transaction_struct->tx_data.need_ack){
					_transaction_struct->wait_for_ack = true;
				}else {
					_transaction_struct->wait_for_ack = false;
					_transaction_struct->tx_data.last_valid_pckt_num++;

					// Byl to posledni pckt?
					if(_transaction_struct->tx_data.last_valid_pckt_num >= (get_pckt_cnt_all(_transaction_struct->tx_data.data_len) - 1)){
						PROT_BASE_INFO("[BASE][%s][TX] Toto byl posledni pckt: callback tx_finished (last TID = %03d).\n", print_itf(), _transaction_struct->tid_last);
						PROT_BASE_TRACE("[BASE][%s] Tx finished callback\n", print_itf());

						_transaction_struct->tid_last = _transaction_struct->tx_data.tid;	// Poznamenam si TID posledni uspesne transakce
						if(base_callback_tx_finished){
							base_callback_tx_finished.call(&_transaction_struct->tx_data);
						}

						PROT_BASE_INFO("[BASE][%s] >>> Ready 6\n", print_itf());
						_transaction_struct->state = BASE_STATE_READY;						// Prechazim do klidoveho stavu.
					}
				}
			}
		}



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
					sprintf(pole, "ITF - default ");
					PROT_BASE_WARNING("[BASE] unknown interface (%d)\n", (uint32_t) _my_itf);
			}
			return pole;
		}
};





#endif /* PROTOCOL_H */

