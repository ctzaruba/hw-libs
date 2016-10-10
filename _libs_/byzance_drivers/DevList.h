/*
 * DevList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
#ifndef BYZANCE_DEVLIST_H_
#define BYZANCE_DEVLIST_H_

// enable or disable debug
#define DEVLIST_DEBUG_ENABLE 		0

#define DEV_LIST_CAPACITY			((uint16_t)32)	// Max. pocet pripojitelnych zarizeni
#define FULL_ID_LENGTH				((uint8_t)24)	// Delka stringu s Full ID

#include "mbed.h"

#if defined(TARGET_BYZANCE_YODAG2)
#include "ExtMem.h"
#include "extmem_config.h"
#include <vector>
#endif

#if DEVLIST_DEBUG_ENABLE
#include "ByzanceLogger.h"
#endif

// v případě změny aktualizovat na wiki jako návratovou hodnotu device->get v commands
typedef enum : unsigned char
{
	ITF_UNKNOWN = 0x00,
	ITF_NRF		= 0x01,
	ITF_RS485 	= 0x02,
	ITF_ERROR	= 0xFF
} ItfEnum_TypeDef;


// v případě změny aktualizovat na wiki jako návratovou hodnotu device->get v commands
typedef enum : unsigned char
{
	STATE_UNKNOWN		= 0x00, // zatím nemá nastavený žádný stav
	STATE_DISCONNECTED	= 0x01, // zařízení je odpojeno
	STATE_ALIVE  		= 0x02, // existuje, ale ještě není enumerováno
	STATE_ENUMERATED	= 0x03,	// je enumerováno a normálně žije
	STATE_TIMEOUT		= 0x04, // několikrát neodpovědělo, ale ještě není prohlášeno za mrtvé
	STATE_DEAD			= 0x05, // prohlášeno za mrtvé
	STATE_ERROR			= 0x06	// error
} StateEnum_TypeDef;


// ifdef musi byt az tu, protoze device potrebuji definice itf a state
#if defined(TARGET_BYZANCE_YODAG2)

typedef enum : unsigned char
{
	DEVLIST_OK			= 0x00, // vše ok
	DEVLIST_REINIT		= 0x01, // snažím se inicializovat už inicializovaný devlist
	DEVLIST_NOT_INIT	= 0x02, // list nebyl inicializovaný a něco po něm chcu
	DEVLIST_FULL		= 0x03, // devlist je plný
	DEVLIST_EMPTY  		= 0x04, // devlist je prázdný
	DEVLIST_OVERFLOW	= 0x05, // devlist overflow - může nastat v případě chyby externí paměti
	DEVLIST_ERROR		= 0xFF
} DevList_TypeDef;

class ExtMem;


struct device_item_struct {
   char					full_id[FULL_ID_LENGTH + 1];	// ASCII full id
   int16_t 				short_id;						// Device Short ID
   ItfEnum_TypeDef		itf;							// interface
   char					saved;							// if its saved in
   StateEnum_TypeDef	state;							// state of the device
   char					timeout_cnt;					// timeout counter
   //char				dummy1;							// dummy byte for sizeof(device_item_struct) == 32 (reserved for future use)
 };



class DevList{

	public:
  
		// inicializace devlistu
		static DevList_TypeDef		init(ExtMem *extmem);

		// přidání zařízení
		static int16_t				add_device(const char *full_id, bool save);
		static int16_t				add_device_OLD(const char *full_id, bool save);

		// zjištění, jestli zařízení existuje podle full nebo short id
		static bool					exist(const char *full_id);
		static bool					exist(int16_t short_id);

		// zjištění full nebo short id
		static int16_t				get_short_id(const char *full_id);
		static char*				get_full_id(int16_t short_id);

		// zjištění interface podle full nebo short id
		static ItfEnum_TypeDef		get_itf(const char *full_id);
		static ItfEnum_TypeDef		get_itf(int16_t short_id);

		// zjištění interface podle full nebo short id
		static char					set_itf(const char *full_id, ItfEnum_TypeDef itf);
		static char					set_itf(int16_t short_id, ItfEnum_TypeDef itf);

		// zjištění stavu podle full id nebo short id
		static StateEnum_TypeDef	get_state(const char *full_id);
		static StateEnum_TypeDef	get_state(int16_t short_id);

		// nastavení stavu podle full id nebo short id
		static char					set_state(const char *full_id, StateEnum_TypeDef state);
		static char					set_state(int16_t short_id, StateEnum_TypeDef state);

		// zjištění timeout counteru full id nebo short id
		static char					get_timeout_cnt(const char *full_id);
		static char					get_timeout_cnt(int16_t short_id);

		// nastavení timeout counteru podle full id nebo short id
		static char					set_timeout_cnt(const char *full_id, char cnt);
		static char					set_timeout_cnt(int16_t short_id, char cnt);

		// Upravi timeout cntr o danou hodnotu
		static char					increase_timeout_cnt(const char *full_id, char value);
		static char					increase_timeout_cnt(int16_t short_id, char value);

		// zjištění, jestli je uložený podle full nebo short id
		static bool					is_saved(const char *full_id);
		static bool					is_saved(int16_t short_id);

		static char* 				get_full_id_at_index(uint32_t index);
		static char					remove_device(const char *full_id);
		static uint32_t 			get_list_max_size();
		static uint32_t 			get_list_capacity();

		static uint32_t 			list_length();

		// docasna testovaci funkce, nepouzivat
		static uint32_t 			list_length_flash();

		static void 				clear_list();

		static void 				print(void);
		// interni vektor, do ktereho se ukladaji vsechna data
		// TODO: udelat to protected, zatim to nefunguje
		static vector<device_item_struct> *_list;

	protected:

		// proměnná, co kontroluje, jestli je devlist inicializovaný
		static bool _initialized;

		// pointer na extmem, ktery se naplni v konstruktoru
		static ExtMem	*_extmem;

		// pocitadlo, kolik platnych zarizeni je ulozeno v externi pameti
		static uint32_t _extmem_device_counter;

		// protected funkce, kterou si devlist volá sám uvnitř
		static char save_to_extmem(device_item_struct *dev);

		// protected funkce, kterou si devlist volá sám uvnitř
		static char remove_from_extmem(const char *full_id);

		static int16_t generate_short_id(void);

	private:

		// konstruktor a destruktor jsou privátní, protože celá třída je statická
		DevList() {};
		~DevList() {};
};

#endif /* TARGET_BYZANCE_YODAG2 */

#endif /* BYZANCE_DEVLIST_H_ */
