/*
 * DevList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
#ifndef BYZANCE_DEVLIST_H_
#define BYZANCE_DEVLIST_H_

// todo: presunout asi do devlist_structs
#define	DEV_LIST_ACTIVITY_CNTR		((uint8_t)32)	// Vychozi hodnota activity cntr.

#include "mbed.h"
#include "byzance_debug.h"
#include "devlist_structs.h"

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)
#include "ExtMem.h"
#include "extmem_config.h"
#include "../byzance/ProtocolDefinitions.h"
#include <vector>
#endif

#ifndef DEVLIST_DEBUGGING
#define DEVLIST_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
#endif

#if DEVLIST_DEBUGGING
	#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define DEVLIST_LOG(...);			ByzanceLogger::log(__VA_ARGS__);
	#else
		#define DEVLIST_LOG(...);			{}
	#endif

	#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define DEVLIST_ERROR(...);			ByzanceLogger::error(__VA_ARGS__);
	#else
		#define DEVLIST_ERROR(...);			{}
	#endif

	#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define DEVLIST_WARNING(...);		ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define DEVLIST_WARNING(...);		{}
	#endif

	#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define DEVLIST_INFO(...);			ByzanceLogger::info(__VA_ARGS__);
	#else
		#define DEVLIST_INFO(...);			{}
	#endif

	#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define DEVLIST_DEBUG(...);			ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define DEVLIST_DEBUG(...);			{}
	#endif

	#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define DEVLIST_TRACE(...);			ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define DEVLIST_TRACE(...);			{}
	#endif

#else
	#define DEVLIST_LOG(...);				{}
	#define DEVLIST_ERROR(...);				{}
	#define DEVLIST_WARNING(...);			{}
	#define DEVLIST_INFO(...);				{}
	#define DEVLIST_DEBUG(...);				{}
	#define DEVLIST_TRACE(...);				{}
#endif

#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)

class DevList{

	public:
  
		// inicializace devlistu
		static DevList_TypeDef		init(ExtMem *extmem);

		// zamknutí nebo odemknutí mqttbufferu,
		// aby bylo možné s ním pracovat bezpečně ve vláknu
		static DevList_TypeDef		lock(uint32_t ms = 10);
		static DevList_TypeDef		unlock();

		// přidání zařízení
		static DevList_TypeDef 		add_device(int16_t * short_id, const char *full_id, const bool save);

		// zjištění, jestli zařízení existuje podle full nebo short id
		static DevList_TypeDef 		exist(bool * found, const char *full_id);
		static DevList_TypeDef 		exist(bool * found, const int16_t short_id);

		//zjisteni/nastaveni IP adresy
		static DevList_TypeDef 		get_ip_addr(uint8_t * ip, const char *full_id);
		static DevList_TypeDef 		set_ip_addr(uint8_t * ip, const char *full_id);

		// zjištění full nebo short id
		static DevList_TypeDef 		get_short_id(int16_t * short_id, const char *full_id);
		static DevList_TypeDef 		get_short_id_at_index(int16_t * short_id, const uint16_t index);
		static DevList_TypeDef 		get_full_id(char **full_id, const int16_t short_id);

		// zjištění aliasu
		static DevList_TypeDef		get_alias(char *alias, char *full_id);
		static DevList_TypeDef		get_alias(char *alias, uint16_t short_id);

		// nastavení aliasu
		static DevList_TypeDef		set_alias(const char *full_id, char *alias);
		static DevList_TypeDef		set_alias(const int16_t short_id, char *alias);

		// zjištění interface podle full nebo short id
		static DevList_TypeDef 		get_itf(ItfEnum_TypeDef * itf, const char *full_id);
		static DevList_TypeDef 		get_itf(ItfEnum_TypeDef * itf, const int16_t short_id);
		static DevList_TypeDef 		get_itf_at_index(ItfEnum_TypeDef * itf, const uint16_t index);

		// nastavení interface podle full nebo short id
		static DevList_TypeDef 		set_itf(const char *full_id, const ItfEnum_TypeDef itf);
		static DevList_TypeDef 		set_itf(const int16_t short_id, const ItfEnum_TypeDef itf);

		// zjištění stavu podle full id nebo short id
		static DevList_TypeDef 		get_state(StateEnum_TypeDef * state, const char *full_id);
		static DevList_TypeDef 		get_state(StateEnum_TypeDef * state, const int16_t short_id);
		static DevList_TypeDef 		get_state_at_index(StateEnum_TypeDef * state, const uint16_t index);

		// nastavení stavu podle full id nebo short id
		static DevList_TypeDef		set_state(const char *full_id, const StateEnum_TypeDef state);
		static DevList_TypeDef 		set_state(const int16_t short_id, const StateEnum_TypeDef state);
		static DevList_TypeDef 		set_state_at_index(const uint16_t index, const StateEnum_TypeDef state);

		// zjištění timeout counteru full id nebo short id
		static DevList_TypeDef 		get_timeout_cnt(unsigned char * cnt, const char *full_id);
		static DevList_TypeDef 		get_timeout_cnt(unsigned char * cnt, int16_t short_id);

		// nastavení timeout counteru podle full id nebo short id
		static DevList_TypeDef 		set_timeout_cnt(const char *full_id, const unsigned char value);
		static DevList_TypeDef 		set_timeout_cnt(const int16_t short_id, const unsigned char value);


		// Upravi timeout cntr o danou hodnotu
		static DevList_TypeDef 		increase_timeout_cnt(const char *full_id, const unsigned char value);
		static DevList_TypeDef 		increase_timeout_cnt(const int16_t short_id, const unsigned char value);


		static DevList_TypeDef 		set_activity_cntr_at_index(const uint16_t index, const unsigned char cntr);
		static DevList_TypeDef 		set_activity_cntr(const char *full_id, const unsigned char cntr);

		static DevList_TypeDef 		get_activity_cntr(unsigned char * cntr, const char *full_id);
		static DevList_TypeDef 		get_activity_cntr_at_index(unsigned char * cntr, const uint16_t index);


		static DevList_TypeDef 		set_time_at_index(const uint16_t index, int32_t time);
		static DevList_TypeDef 		get_time_at_index(int32_t * time, const uint16_t index);

		// zjištění, jestli je uložený podle full nebo short id
		static DevList_TypeDef 		is_saved(bool * saved, const char *full_id);
		static DevList_TypeDef 		is_saved(bool * saved, const int16_t short_id);
		static DevList_TypeDef 		is_saved_at_index(bool * saved, const uint16_t index);

		static DevList_TypeDef 		get_full_id_at_index(char ** full_id, const uint32_t index);

		static DevList_TypeDef		remove_device(const char *full_id, bool from_ram, bool from_flash);
		static DevList_TypeDef		remove_device(const char *full_id);

		static uint32_t 			get_list_max_size();
		static uint32_t 			get_list_capacity();
		static uint32_t 			get_list_length();
		static uint32_t 			get_list_length_flash();	// docasna testovaci funkce, nepouzivat

		static void 				clear_list();
		static DevList_TypeDef		print_state_list(StateEnum_TypeDef temp_state, char * string_state);
		static DevList_TypeDef		print(void);

		// interni vektor, do ktereho se ukladaji vsechna data
		// TODO: udelat to protected, zatim to nefunguje
		static vector<device_item_struct> *_list;

	protected:

		// proměnná, co kontroluje, jestli je devlist inicializovaný
		static bool _initialized;

		static Timer * _devlist_timer;

		// pointer na extmem, ktery se naplni v konstruktoru
		static ExtMem	*_extmem;

		// pocitadlo, kolik platnych zarizeni je ulozeno v externi pameti
		static uint32_t _extmem_device_counter;

		// protected funkce, kterou si devlist volá sám uvnitř
		static char save_to_extmem(device_item_struct *dev);

		// protected funkce, kterou si devlist volá sám uvnitř
		static char remove_from_extmem(const char *full_id);

		static DevList_TypeDef generate_short_id(int16_t * short_id);
		static DevList_TypeDef full_id_check(const char * full_id);

		static Mutex _mutex;

	private:

		// konstruktor a destruktor jsou privátní, protože celá třída je statická
		DevList() {};
		~DevList() {};
};

#endif /* TARGET_BYZANCE_YODAG2 */

#endif /* BYZANCE_DEVLIST_H_ */
