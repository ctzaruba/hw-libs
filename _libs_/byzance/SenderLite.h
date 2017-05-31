/*
 * SenderLite.h
 *
 *  Created on: 30. 5. 2017
 *      Author: Viktor
 */

#ifndef BYZANCE_SENDERLITE_H_
#define BYZANCE_SENDERLITE_H_


#include "SerialPckt.h"
#include "ProtocolDriverBase.h"
#include "ProtocolBase.h"
#include "ProtocolPlus.h"


#include "MqttBuffer.h"
#include "ExtMem.h"
#include "DevList.h"
#include "byzance_debug.h"
#include "MsgIdBuffer.h"

#define		MQTT_BUFF_ADD_REPEAT			(32)	// Kolikrat se pokusim vlozit predana data do odesilaciho bufferu.
#define		SENDER_TIMEOUT_LIMIT			(24)		// Hranice, nad kterou device prohlasim za mrtvy (metrika neni 1 fail  -. prictu 1,  dle zavaznosti)
#define		SENDER_DEAD_LIMIT				(40)		// Hranice, nad kterou device prohlasim za mrtvy (metrika neni 1 fail  -. prictu 1,  dle zavaznosti)


#define		DEV_MAN_POWER_UP_TIME			(8000)	// Cas v ms od startu MCU, po kterem zacne Device Manager konat svoji praci.
#define		DEV_MAN_PERIOD					(2400)	// Cas v ms, jak casto se vola device manager

#define 	RADIO_MAN_ATTEMPT				(10)
#define 	RADIO_MAN_ADDRESSES				(64)
#define 	RADIO_MAN_STEP_SIZE				(0xAA)
#define		RADIO_MAN_BEACON_TX_PERIOD		((uint32_t)5000)

#define		PING_MAN_TX_PERIOD				((uint32_t)5000)		// S jakou paeridou se vysila stridave beacon a ping pckt.
#define		PING_MAN_RX_TIMEOUT				((uint32_t)32000)		// Po jake dobe dojde k preladeni na sedrvisni frekvenci bez prijmu pingu.



// Stavy pro device manager.
enum DEV_MAN_STATES : uint8_t{
	DEV_MAN_POWER_UP = 0,
	DEV_MAN_ACTIVE,
	DEV_MAN_DISABLE
};

// Stavy pro frontu v device manageru (enumerace bezdratu je beacon + enuemrace, ma to dve faze).
enum DEV_MAN_SUBSTATES : uint8_t{
	DEV_MAN_SUB_BEACON_SEND = 0,
	DEV_MAN_SUB_BEACON_WAIT,
	DEV_MAN_SUB_ENUM,
	DEV_MAN_SUB_DISABLE
};


struct {
	DEV_MAN_STATES				state;				// Stav spravce zarizeni.
	DEV_MAN_STATES				state_backup;		// Zaloha stavu na prechodnou dobu.
	Countdown 					power_up_cntdwn;	// Cas od spusteni spravce zarizeni.

	int16_t						enum_device_index;	// Index zarizeni, ktere budu enumerovat.
	bool						enum_broadcast;		// Vynucuju enuemraci na broadcast (typ brute=true/false).
	bool						enum_brute;			// Enumerace uplne vsech zarizeni? (platne pouze pro brodcast == true)
	uint16_t					sub_state_cntr;		// Pocitadlo pokusu sub_state casti.
} typedef DevManStructTypeDef;



// Stavy pro device manager.
enum RADIO_MAN_STATES : uint8_t{
	RADIO_MAN_POWER_UP = 0,
	RADIO_MAN_SEARCHING,			// Faze hledani volne HW adresy pro vysilani.
	RADIO_MAN_FOUND,				// Adresa nalezena, je potreba dat vedet device, kam se maji prepnout.
	RADIO_MAN_FINISHED,				// vyber a prepnuti na novou adresu hotovo.
	RADIO_MAN_SEND_BEACON,
	RADIO_MAN_SEND_PING,
	RADIO_MAN_NOTHING
};


struct {
#if defined(TARGET_BYZANCE_YODAG2)
	int32_t 					seeking_start_time;		// Cas od prvni aktivity radio control manageru.
	uint8_t 					scan_cntr = 0;			// Pocitadlo pruchodu na jedne konkreteni adrese.
	uint8_t 					addr_cntr = 0;			// Pocitadlo projitych adres.
	uint32_t 					addr_temp = 0;			// Promenna pro docasne ulozeni adresy NRF cipu.
	uint32_t 					addr_backup = 0;		// Zaloha vybranne adresy NRF cipu.
	uint8_t 					send_cntr = 0;			// Kolikrat jsem beacon vyslal
	int32_t						last_beacon_tx_time;	// Casovani pro periodicke odesilani beacon packetu.
	RADIO_MAN_STATES			state;					// Stav radio manageru.
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
	int32_t						last_beacon_rx_time;	// Cas posledniho prijmu beaconu. Pro rizeni uvaznuti na adrese poslane v beaconech.
	bool						new_beacon;				// Flag proto, jestli prisel novy beacon a jestli byl uz zpracovan.
#endif
} typedef RadioControlStructTypeDef;



struct {
#if defined(TARGET_BYZANCE_YODAG2)
	int32_t						last_tx_time;			// Cas odeslani pingu.
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	int32_t						last_rx_time;			// Cas prijmu pingu.
#endif

	Countdown					cntdwn;
}typedef PingManagerStructTypeDef;




#ifndef SENDER_DEBUGGING
#define SENDER_DEBUGGING_LEVEL						DEBUG_LEVEL_NONE
#endif

#if SENDER_DEBUGGING
	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SENDER_LOG(...);					ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SENDER_LOG(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SENDER_ERROR(...);					ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SENDER_ERROR(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SENDER_WARNING(...);				ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SENDER_WARNING(...);				{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SENDER_INFO(...);					ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SENDER_INFO(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SENDER_DEBUG(...);					ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SENDER_DEBUG(...);					{}
	#endif

	#if SENDER_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SENDER_TRACE(...);					ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SENDER_TRACE(...);					{}
	#endif

#else
	#define SENDER_LOG(...);						{}
	#define SENDER_ERROR(...);						{}
	#define SENDER_WARNING(...);					{}
	#define SENDER_INFO(...);						{}
	#define SENDER_DEBUG(...);						{}
	#define SENDER_TRACE(...);						{}
#endif






#ifndef SENDER_DEV_MAN_DEBUGGING
#define SENDER_DEV_MAN_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if SENDER_DEV_MAN_DEBUGGING
	#if SENDER_DEV_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SENDER_DEV_MAN_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SENDER_DEV_MAN_LOG(...);			{}
	#endif

	#if SENDER_DEV_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SENDER_DEV_MAN_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SENDER_DEV_MAN_ERROR(...);			{}
	#endif

	#if SENDER_DEV_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SENDER_DEV_MAN_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SENDER_DEV_MAN_WARNING(...);		{}
	#endif

	#if SENDER_DEV_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SENDER_DEV_MAN_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SENDER_DEV_MAN_INFO(...);			{}
	#endif

	#if SENDER_DEV_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SENDER_DEV_MAN_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SENDER_DEV_MAN_DEBUG(...);			{}
	#endif

	#if SENDER_DEV_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SENDER_DEV_MAN_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SENDER_DEV_MAN_TRACE(...);			{}
	#endif

#else
	#define SENDER_DEV_MAN_LOG(...);				{}
	#define SENDER_DEV_MAN_ERROR(...);				{}
	#define SENDER_DEV_MAN_WARNING(...);			{}
	#define SENDER_DEV_MAN_INFO(...);				{}
	#define SENDER_DEV_MAN_DEBUG(...);				{}
	#define SENDER_DEV_MAN_TRACE(...);				{}
#endif



#ifndef SENDER_RADIO_MAN_DEBUGGING
#define SENDER_RADIO_MAN_DEBUGGING_LEVEL			DEBUG_LEVEL_NONE
#endif

#if SENDER_RADIO_MAN_DEBUGGING
	#if SENDER_RADIO_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SENDER_RADIO_MAN_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SENDER_RADIO_MAN_LOG(...);			{}
	#endif

	#if SENDER_RADIO_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SENDER_RADIO_MAN_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SENDER_RADIO_MAN_ERROR(...);		{}
	#endif

	#if SENDER_RADIO_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SENDER_RADIO_MAN_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SENDER_RADIO_MAN_WARNING(...);		{}
	#endif

	#if SENDER_RADIO_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SENDER_RADIO_MAN_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SENDER_RADIO_MAN_INFO(...);			{}
	#endif

	#if SENDER_RADIO_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SENDER_RADIO_MAN_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SENDER_RADIO_MAN_DEBUG(...);		{}
	#endif

	#if SENDER_RADIO_MAN_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SENDER_RADIO_MAN_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SENDER_RADIO_MAN_TRACE(...);		{}
	#endif

#else
	#define SENDER_RADIO_MAN_LOG(...);				{}
	#define SENDER_RADIO_MAN_ERROR(...);			{}
	#define SENDER_RADIO_MAN_WARNING(...);			{}
	#define SENDER_RADIO_MAN_INFO(...);				{}
	#define SENDER_RADIO_MAN_DEBUG(...);			{}
	#define SENDER_RADIO_MAN_TRACE(...);			{}
#endif





#ifndef SENDER_PING_DEBUGGING
#define SENDER_PING_DEBUGGING_LEVEL					DEBUG_LEVEL_NONE
#endif

#if SENDER_PING_DEBUGGING
	#if SENDER_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SENDER_PING_LOG(...);				ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SENDER_PING_LOG(...);				{}
	#endif

	#if SENDER_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SENDER_PING_ERROR(...);				ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SENDER_PING_ERROR(...);				{}
	#endif

	#if SENDER_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SENDER_PING_WARNING(...);			ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SENDER_PING_WARNING(...);			{}
	#endif

	#if SENDER_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SENDER_PING_INFO(...);				ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SENDER_PING_INFO(...);				{}
	#endif

	#if SENDER_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SENDER_PING_DEBUG(...);				ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SENDER_PING_DEBUG(...);				{}
	#endif

	#if SENDER_PING_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SENDER_PING_TRACE(...);				ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SENDER_PING_TRACE(...);				{}
	#endif

#else
	#define SENDER_PING_LOG(...);					{}
	#define SENDER_PING_ERROR(...);					{}
	#define SENDER_PING_WARNING(...);				{}
	#define SENDER_PING_INFO(...);					{}
	#define SENDER_PING_DEBUG(...);					{}
	#define SENDER_PING_TRACE(...);					{}
#endif




#ifndef SENDER_BEACON_DEBUGGING
#define SENDER_BEACON_DEBUGGING_LEVEL					DEBUG_LEVEL_NONE
#endif

#if SENDER_BEACON_DEBUGGING
	#if SENDER_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define SENDER_BEACON_LOG(...);					ByzanceLogger::log(__VA_ARGS__);
	#else
		#define SENDER_BEACON_LOG(...);					{}
	#endif

	#if SENDER_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define SENDER_BEACON_ERROR(...);				ByzanceLogger::error(__VA_ARGS__);
	#else
		#define SENDER_BEACON_ERROR(...);				{}
	#endif

	#if SENDER_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define SENDER_BEACON_WARNING(...);				ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define SENDER_BEACON_WARNING(...);				{}
	#endif

	#if SENDER_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define SENDER_BEACON_INFO(...);				ByzanceLogger::info(__VA_ARGS__);
	#else
		#define SENDER_BEACON_INFO(...);				{}
	#endif

	#if SENDER_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define SENDER_BEACON_DEBUG(...);				ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define SENDER_BEACON_DEBUG(...);				{}
	#endif

	#if SENDER_BEACON_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define SENDER_BEACON_TRACE(...);				ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define SENDER_BEACON_TRACE(...);				{}
	#endif

#else
	#define SENDER_BEACON_LOG(...);						{}
	#define SENDER_BEACON_ERROR(...);					{}
	#define SENDER_BEACON_WARNING(...);					{}
	#define SENDER_BEACON_INFO(...);					{}
	#define SENDER_BEACON_DEBUG(...);					{}
	#define SENDER_BEACON_TRACE(...);					{}
#endif



class SerialProtocol;
class WirelessProtocol;
class ProtocolPlus;
class MqttBuffer;
class MessageIdBuffer;
class IntMem;
class ExtMem;
class ByzanceSpi;

class SenderLite{
	public:
		SenderLite(ExtMem * ext_mem, ByzanceSpi * byz_spi);

		void 					init(void);
		osThreadId 				get_my_id(void);

		void 					run(void);

		//void 					force_enum_with_beacon(bool broadcast, bool brute, int16_t device_index);
		void 					force_enum(bool broadcast, bool brute, int16_t device_index);
		MqttBuffer_Err_TypeDef 	send_msg(message_struct * msg);


#if defined(TARGET_BYZANCE_YODAG2)
		uint8_t 				send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type);
		void 					exchange_id_force_start(void);
		uint32_t 				get_update_status(int16_t * short_id, bool * failed);

		void 					beacon_tx_finished(void);
		void					beacon_tx_failed(void);
		//void 					enum_tx_failed(void);	// todo nemazat z kodu, ale neprijde mi to dulezte
		void 					ping_tx_finished(void);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
		StateEnum_TypeDef 		get_state(void);
		char * 					print_state(void);
	//	int16_t 				get_my_short_id(void);
		void 					ping_rx_finished(const uint32_t address, const uint8_t index);
#endif



		void attach_sender_callback_rx_finished(void (*function)(const message_struct * msg));
		void attach_sender_callback_tx_finished(void (*function)(const message_struct * msg));
		void attach_sender_callback_overflow(void (*function)(uint8_t));
		void attach_sender_callback_tx_failed(void (*function)(uint8_t, message_struct *));

		void data_rx_finished(void);



		template<typename Tloc>
		void attach_sender_callback_rx_finished(Tloc *object, void (Tloc::*member)(const message_struct *)) {
			_sender_callback_rx_finished.attach(object, member);
		}
		template<typename Tloc>
		void attach_sender_callback_tx_finished(Tloc *object, void (Tloc::*member)(const message_struct *)) {
			_sender_callback_tx_finished.attach(object, member);
		}




#if defined(TARGET_BYZANCE_YODAG2)
		void attach_sender_callback_new_device_found(void (*function)(const char *));
		void attach_dev_list(DevList * dev_list);
#endif
#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		void attach_sender_callback_connected(void (*function)(int16_t));
		void attach_byzance_callback_binary_transfered(void (*function)(const bool success, const BIN_TYPE bin_type));
#endif

		void attach_int_mem(IntMem * int_mem);


		void sender_lite_callback_rx_finished(const uint8_t * data, const uint16_t data_len, const int16_t src_short_id);
		void sender_lite_callback_tx_finished(const uint8_t * data, const uint16_t data_len, const int16_t src_short_id);
		void sender_lite_callback_overflow(const uint8_t type);
		void sender_lite_callback_tx_failed(const uint8_t * data, const uint16_t data_len, const int16_t dest_short_id);
#if defined(TARGET_BYZANCE_YODAG2)
		void sender_callback_new_device_found(const char* param);
		void sender_bin_callback_tx_end(const bool success, const BIN_TYPE type);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		void sender_callback_connection_change(const int16_t param);
		void sender_bin_callback_rx_end(const bool success, const BIN_TYPE type);
#endif

// FIXME protected:
#if defined(TARGET_BYZANCE_YODAG2)
		ProtocolDriverBase							* _driver_rs485;
		ProtocolBase								* _base_rs485;
		ProtocolPlus								* _plus_rs485;

		DigitalIn									* _bus_de;
		DevList										* _p_dev_list;
		Callback<void(const char*)> 				_sender_callback_new_device_found;


#endif

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2)
		Callback<void(int16_t)> 					_sender_callback_connection_change;
		Callback<void(const bool, const BIN_TYPE)> 	_sender_callback_rx_end;
#endif
#if defined(TARGET_BYZANCE_BUSKITG2)
		ProtocolDriverBase							* _driver_rs485;
		ProtocolBase								* _base_rs485;
		ProtocolPlus								* _plus_rs485;
#endif


#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)
		//RadioControlStructTypeDef					_radio_man;
#endif
		PingManagerStructTypeDef					_ping_man;

		DevManStructTypeDef							_dev_man;

		//DeviceStateStructTypeDef					_my_id;


		  MqttBuffer_Err_TypeDef add_rx_msg_helper(message_struct * msg, int16_t device_short_id);
// FIXME protected:
protected:
		ItfEnum_TypeDef 							_bin_last_interface;
		bool										_bin_failed;				// byl vyvolan callback se selhanim prenosu binarky.
		int16_t										_bin_short_id;


		Callback<void(const message_struct *)> 		_sender_callback_rx_finished;
		Callback<void(const message_struct *)> 		_sender_callback_tx_finished;
		Callback<void(uint8_t)> 					_sender_callback_overflow;
		Callback<void(uint8_t, message_struct *)> 	_sender_callback_tx_failed;



		void			device_manager(void);
		void 			ping_manager(void);
//		MqttBuffer_Err_TypeDef  buffer_processing(void);
		void 					add_rx_msg_convertor(const uint8_t * data, message_struct * msg);
};


#endif /* BYZANCE_SENDERLITE_H_ */



