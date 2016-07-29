/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
#if defined(TARGET_BYZANCE_YODAG2)

#include "DevList.h"

vector<device_item_struct> *DevList::_list;
ExtMem *DevList::_extmem;

uint32_t DevList::_extmem_device_counter = 0;

DevList::DevList(ExtMem *extmem){

	if(extmem!=NULL){
		DevList::_extmem = extmem;
	}

	device_item_struct tmp_dev;
	//uint32_t devlist_counter = 0;

	// predalokuje vektor pro DEV_LIST_CAPACITY zarizeni
	DevList::_list = new vector<device_item_struct> (DEV_LIST_CAPACITY);
	DevList::_list->clear();

	// načte se, kolik zařízení je uložených ve flash
	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	// ExtMem is cleared and not initialized
	if(DevList::_extmem_device_counter == 0xFFFFFFFF){
		DevList::_extmem_device_counter = 0;
		// update with fixed value
		DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist_counter=%d\n", DevList::_extmem_device_counter);
	#endif

	// nacte ulozene zarizeni z extmem
	for(uint32_t i = 0; i<DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
		// ulozi do vektoru
		DevList::_list->push_back(tmp_dev);
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("[device %d] fullID = %s, itf=%d\n", i, tmp_dev.full_id, tmp_dev.itf);
		#endif
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("*** End of constructor ***\n");
	#endif

}

int16_t DevList::add_device(char *full_id, bool save, uint8_t itf){

	device_item_struct tmp_dev;
	int16_t short_id = 0;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::debug("Zarizeni %s existuje a ma short id =%d\n", full_id, i);
			#endif
			return i;
		}
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("Zarizeni %s zatim v listu neexistuje\n", full_id);
	#endif

	short_id = DevList::_list->size();

	// vytvori se zarizeni
	strcpy(tmp_dev.full_id, full_id);
	tmp_dev.itf = itf;

	// prida nove vznikly device do RAM do vektoru
	DevList::_list->push_back(tmp_dev);

	if(save){

		// nacte z extmem counter zarizeni
		// zarizeni jsou uz nactene z konstruktoru
		//DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &devlist_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("Pridavane zarizeni se BUDE ukladat do extmem\n");
		ByzanceLogger::debug("extmem devlist_counter=%08X\n", DevList::_extmem_device_counter);
		#endif

		// alokuje do extmem novou polozku devlistu
		DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + DevList::_extmem_device_counter*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));

		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("device saved\n");
		#endif

		// zvetsi velikost devlistu
		DevList::_extmem_device_counter++;

		// ulozi novou velikost devlistu
		DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("new devlist_counter=%08X\n", DevList::_extmem_device_counter);
		#endif

	} else {
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("Pridavane zarizeni se NEbude ukladat extmem\n");
		#endif
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("Ulozeno\n");
	#endif

	return short_id;

}

int16_t DevList::get_short_id(char *full_id){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			return i;
		}
	}

	// nebylo nalezeno full_id v listu
	return -3;

}

char* DevList::get_full_id(uint16_t short_id){

	// de fakto to samé, co funkce get_full_id_at_index

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=short_id) return NULL;

	return _list->at(short_id).full_id;

}

char DevList::get_itf(char *full_id){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			return _list->at(i).itf;
		}
	}

	// nebylo nalezeno full_id v listu
	return -3;

}

char* DevList::get_full_id_at_index(uint32_t index){

	// de fakto to samé, co funkce get_full_id_at_index

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=index) return NULL;

	return _list->at(index).full_id;

}

char DevList::remove_device(char *full_id){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			// smaze i-tý prvek
			_list->erase(_list->begin() + i);
			return 1;
		}
	}

	// todo: zarizeni se musi smazat i z extmem
	// todo: extmem se prvni prohleda, jestli tam to zarizeni vubec je, aby se pripadne smazalo
	// todo: vsechny zarizeni v extmem za timto zarizenim se musi preindexovat o jedno min

	return 0;
}
    
uint32_t DevList::list_length(){

	return DevList::_list->size();
}

#endif
