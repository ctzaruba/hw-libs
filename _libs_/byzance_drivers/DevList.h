/*
 * DevList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
#ifndef BYZANCE_DEVLIST_H_
#define BYZANCE_DEVLIST_H_


#define DEV_LIST_CAPACITY			((uint16_t)32)	// Max. pocet pripojitelnych zarizeni
#define FULL_ID_LENGTH				((uint8_t)24)	// Delka stringu s Full ID

#define	DEV_LIST_ACTIVITY_CNTR		((uint8_t)32)	// Vychozi hodnota activity cntr.


#include "mbed.h"
#include "byzance_debug.h"

#if defined(TARGET_BYZANCE_YODAG2)
#include "ExtMem.h"
#include "extmem_config.h"
#include "../byzance/ProtocolDefinitions.h"
#include <vector>
#endif

// V bootloaderu neexistuje debug vec
#if defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
#define DEVLIST_DEBUGGING_LEVEL				DEBUG_LEVEL_NONE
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





// v případě změny aktualizovat na wiki jako návratovou hodnotu device->get v commands
typedef enum : unsigned char {
	ITF_UNKNOWN = 0x00,
	ITF_NRF		= 0x01,
	ITF_RS485 	= 0x02,
	ITF_ERROR	= 0xFF
} ItfEnum_TypeDef;


// v případě změny aktualizovat na wiki jako návratovou hodnotu device->get v commands
typedef enum : unsigned char {
	DEV_STATE_UNKNOWN		= 0x00, // Device zatim nema nastaveny zadny stav, tj po startu.
	DEV_STATE_DISCONNECTED	= 0x01, // Device je odpojeno - Homer si s nim nechce povidat.
	DEV_STATE_ADD			= 0x02, // Device se bude enumerovat (prechodny stav), Yoda poslal prikaz add.
	DEV_STATE_ALIVE  		= 0x03, // Enumerace probiha (prechodny stav).
	DEV_STATE_ENUMERATED	= 0x04,	// Je enumerovano a normalne zije a komunikuje.
	DEV_STATE_REMOVE		= 0x05,	// Device se ma zakazat (prechodny stav), Yoda poslal prikaz remove.
	DEV_STATE_TIMEOUT		= 0x14, // Nekolikrat neodpovedelo, ale jeste neni prohlaseno za mrtve.
	DEV_STATE_DEAD			= 0x15, // Prohlaseno za mrtve - neodpovida.
	DEV_STATE_LOST			= 0x16,	// Device prestal slyset ping zpravy.
	DEV_STATE_ERROR			= 0x20	// error
} StateEnum_TypeDef;




// ifdef musi byt az tu, protoze device potrebuji definice itf a state
#if defined(TARGET_BYZANCE_YODAG2)

typedef enum : unsigned char {
	DEVLIST_OK				= 0x00, // vše ok
	DEVLIST_REINIT			= 0x01, // snažím se inicializovat už inicializovaný devlist
	DEVLIST_NOT_INIT		= 0x02, // list nebyl inicializovaný a něco po něm chcu
	DEVLIST_FULL			= 0x03, // devlist je plný
	DEVLIST_EMPTY  			= 0x04, // devlist je prázdný
	DEVLIST_OVERFLOW		= 0x05, // devlist overflow - může nastat v případě chyby externí paměti
	DEVLIST_SHORT_ID_GEN	= 0x06, // chyba pri generovani short id
	DEVLIST_INVALID_INPUT	= 0x07, // nevalidni vstupni parametr funkce
	DEVLIST_INVALID_DEVICE  = 0x08, // Device s danym Full/Short ID neexistuje
	DEVLIST_BUSY			= 0x09, // devlist vyuziva jine vlakno a nepodarilo se ho odemknout v ziskanem case
	DEVLIST_ERROR			= 0xFF
} DevList_TypeDef;

class ExtMem;


struct device_item_struct {
   char					full_id[FULL_ID_LENGTH + 1];	// ASCII full id
   int16_t 				short_id;						// Device Short ID
   ItfEnum_TypeDef		itf;							// interface
   unsigned char		saved;							// if its saved in
   StateEnum_TypeDef	state;							// state of the device
   unsigned char		timeout_cnt;					// timeout counter
   unsigned char		activity_cntr;                  // Pomocna promenna pro pro beh device manageru
   int32_t				time;							//Pomocna promenna pro pro casovani device manageru
 };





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

		// zjištění full nebo short id
		static DevList_TypeDef 		get_short_id(int16_t * short_id, const char *full_id);
		static DevList_TypeDef 		get_short_id_at_index(int16_t * short_id, const uint16_t index);
		static DevList_TypeDef 		get_full_id(char **full_id, const int16_t short_id);

		// zjištění interface podle full nebo short id
		static DevList_TypeDef 		get_itf(ItfEnum_TypeDef * itf, const char *full_id);
		static DevList_TypeDef 		get_itf(ItfEnum_TypeDef * itf, const int16_t short_id);
		static DevList_TypeDef 		get_itf_at_index(ItfEnum_TypeDef * itf, const uint16_t index);

		// zjištění interface podle full nebo short id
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
		static void 				print_state_list(StateEnum_TypeDef temp_state, char * string_state);
		static void 				print(void);
		static void 				test_read_mem(void);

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
