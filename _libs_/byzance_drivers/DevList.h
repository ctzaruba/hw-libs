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
#include "ExtMem.h"
#include "extmem_config.h"
#include <vector>

#if DEVLIST_DEBUG_ENABLE
	#include "ByzanceLogger.h"
#endif


typedef enum
{
	ITF_NRF		= 0x01,
	ITF_RS485 	= 0x02,
	ITF_ERR 	= 0xFF
} ItfEnum_TypeDef;



struct device_item_struct {
   char				full_id[FULL_ID_LENGTH + 1];	// ASCII full id
   ItfEnum_TypeDef	itf;							// interface
   char				saved;							// if its saved in
   char				state;							// state of the device
   char				timeout_cnt;					// timeout counter
   char				dummy1;							// dummy byte for sizeof(device_item_struct) == 32 (reserved for future use)
   char				dummy2;							// dummy byte for sizeof(device_item_struct) == 32 (reserved for future use)
   char				dummy3;							// dummy byte for sizeof(device_item_struct) == 32 (reserved for future use)
};

#if defined(TARGET_BYZANCE_YODAG2)


class DevList{

	public:
  
		DevList(ExtMem *extmem);
		~DevList() {};

		static int16_t			add_device(char *full_id, bool save, ItfEnum_TypeDef itf = ITF_ERR);
		static int16_t			get_short_id(const  char *full_id);
		static char*			get_full_id(uint16_t short_id);
		static ItfEnum_TypeDef	get_itf(const char *full_id);
		static char* 			get_full_id_at_index(uint32_t index);
		static char				remove_device(char *full_id);
		static bool				exist(char *full_id);
		static bool				exist(uint16_t short_id);
		static bool				is_saved(char *full_id);
		static bool				is_saved(uint16_t short_id);

		static uint32_t 		get_list_max_size();
		static uint32_t 		get_list_capacity();
		static uint32_t 		list_length();
		static void 			clear_list();

	protected:

		// interni vektor, do ktereho se ukladaji vsechna data
		static vector<device_item_struct> *_list;

		// pointer na extmem, ktery se naplni v konstruktoru
		static ExtMem	*_extmem;

		// pocitadlo, kolik platnych zarizeni je ulozeno v externi pameti
		static uint32_t _extmem_device_counter;
};

#endif /* TARGET_BYZANCE_YODAG2 */

#endif /* BYZANCE_DEVLIST_H_ */
