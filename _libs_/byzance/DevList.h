/*
 * DevList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */


#ifndef BYZANCE_DEVLIST_H_
#define BYZANCE_DEVLIST_H_

// enable or disable debug
#define DEVLIST_DEBUG_ENABLE 1

#define DEV_LIST_CAPACITY			((uint16_t)128)	// Max. pocet pripojitelnych zarizeni
#define FULL_ID_LENGTH				((uint8_t)24)	// Delka stringu s Full ID

#if defined(TARGET_BYZANCE_YODAG2)


#include "mbed.h"
//#include "ProtocolDefinitions.h"
#include "ByzanceLogger.h"
#include "ExtMem.h"
#include "extmem_config.h"
#include<vector>




struct device_item_struct {
   char		full_id[FULL_ID_LENGTH + 1];	// ASCII full id
   char		itf;							// interface
};

class DevList{

	public:
  
		DevList(ExtMem *extmem);
		~DevList() {};

		static int16_t	add_device(char *full_id, bool save, uint8_t itf = 0);
		static int16_t	get_short_id(char *full_id);
		static char*	get_full_id(uint16_t short_id);
		static char		get_itf(char *full_id);
		static char* 	get_full_id_at_index(uint32_t index);
		static char		remove_device(char *full_id);

		static uint32_t  list_length();

	protected:

		// interni vektor, do ktereho se ukladaji vsechna data
		static vector<device_item_struct> *_list;

		// pointer na extmem, ktery se naplni v konstruktoru
		static ExtMem	*_extmem;

		// pocitadlo, kolik platnych zarizeni je ulozeno v externi pameti
		static uint32_t _extmem_device_counter;
};

#endif /* BYZANCE_DEVLIST_H_ */

#endif
