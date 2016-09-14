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
bool DevList::_initialized = 0;

/**
 * @brief	DevList constructor
 * @param	Pointer to ExtMem structure
 * @retval	==0 - ok
 * 			!=0 - error code
 */
char DevList::init(ExtMem *extmem){

	if(DevList::_initialized) return DEVLIST_NOT_INIT;

	if(extmem!=NULL){
		DevList::_extmem = extmem;
	}

	device_item_struct tmp_dev;
	//uint32_t devlist_counter = 0;

	// predalokuje vektor pro DEV_LIST_CAPACITY zarizeni
	DevList::_list = new vector<device_item_struct> (DEV_LIST_CAPACITY);

	// asi není nutné, ale pro jistotu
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
	ByzanceLogger::debug("devlist: extmem_device_counter=%d\n", DevList::_extmem_device_counter);
	#endif

	/*
	 * DEVLIST OVERFLOW
	 * může to nastat např. když se smaže extmem a nastaví se tam nějaká divnohodnota
	 */
	if(DevList::_extmem_device_counter>DEV_LIST_CAPACITY) return DEVLIST_OVERFLOW;

	// nacte ulozene zarizeni z extmem
	for(uint32_t i = 0; i<DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
		// ulozi do vektoru
		tmp_dev.saved = true;
		DevList::_list->push_back(tmp_dev);
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("devlist: extmem device short_id = %d, full_id = %s\n", i, tmp_dev.full_id);
		#endif
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: init end\n");
	#endif

	DevList::_initialized = true;

	return DEVLIST_OK;
}

/**
 * @brief	Add new device to DevList
 * @param	full_id	- pointer to full_id array (24 characters)
 * @param	save	- save to flash or not
 * @param	itf		- interface number
 * @retval	< 0		- error
 * 			>=0 	- short ID
 */
int16_t DevList::add_device(char *full_id, bool save, ItfEnum_TypeDef itf){

	if(!DevList::_initialized) return DEVLIST_NOT_INIT;

	device_item_struct tmp_dev;
	int16_t short_id = 0;

#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: list size %d, max size=%d, capacity=%d\n", 	_list->size(), _list->max_size(), _list->capacity());
	wait_ms(20);
#endif


	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	/*
	 * zařízení zatím v listu už existuje
	 * přidání vrátí jeho short id a aktualizuje interface
	 * pokud zařízení nebylo uloženo, tak ho uloží
	 */
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::debug("devlist: zarizeni %s existuje a ma short id = %d\n", full_id, i);
			#endif

			// aktualizuju mu interface
			_list->at(i).itf = itf;

			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::debug("devlist: itf nastaven na = %d \n", itf);
			#endif

			// tu se ulozi do extmem, pokud nebylo ulozeno
			if(_list->at(i).saved==0){
				DevList::save_to_extmem(&DevList::_list->at(i));
			}

			return i;
		}
	}

	/*
	 * zařízení zatím v listu neexistuje - budu vytvářet nové
	 */

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: zarizeni %s zatim v RAM neexistuje\n", full_id);
	#endif

	short_id = DevList::_list->size();

	// vytvori se zarizeni
	strcpy(tmp_dev.full_id, full_id);
	tmp_dev.itf		= itf;
	tmp_dev.state	= STATE_UNKNOWN;

	if(save){
		tmp_dev.saved	= 1;
	} else {
		tmp_dev.saved	= 0;
	}

	// prida nove vznikly device do RAM do vektoru
	DevList::_list->push_back(tmp_dev);

	if(save){
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("devlist: zarizeni %s se BUDE ukladat do extmem\n", full_id);
		#endif
		// prida nove vznikly device do extmem
		save_to_extmem(&tmp_dev);

	} else {
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::debug("devlist: zarizeni %s se NEBUDE ukladat do extmem\n", full_id);
		#endif
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: add device end, vrati se short_id = %d\n", short_id);
	#endif

	return short_id;

}

/**
 * @brief	Check if device exists in RAM
 * @param	full_id		- device full id
 * @retval	true		- exists
 * 			false		- doesn't exist
 */
bool DevList::exist(char *full_id){

	if(!DevList::_initialized) return false;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			return true;
		}
	}

	return false;
}

/**
 * @brief	Check if device exists in RAM
 * @param	short_id	- device short_id
 * @retval	true		- exists
 * 			false		- doesn't exist
 */
bool DevList::exist(uint16_t short_id){

	if(!DevList::_initialized) return false;

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=short_id){
		return false;
	} else {
		return true;
	}
}

/**
 * @brief	Get short id for given full id
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval	< 0		- error
 * 			>=0 	- short ID
 */
int16_t DevList::get_short_id(const char *full_id){

	if(!DevList::_initialized) return -1;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -2;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -3;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id)==0){
			return i;
		}
	}

	// nebylo nalezeno full_id v listu
	return -4;

}

/**
 * @brief	Get full id for given short id
 * @param	short_id- short id of requested device
 * @retval	NULL	- error
 * 			>=0 	- full ID
 */
char* DevList::get_full_id(uint16_t short_id){

	if(!DevList::_initialized) return NULL;

	// de fakto to samé, co funkce get_full_id_at_index

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=short_id) return NULL;

	return _list->at(short_id).full_id;

}

/**
 * @brief	Determine interface of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
ItfEnum_TypeDef DevList::get_itf(const char *full_id){

	if(!DevList::_initialized) return ITF_ERROR;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return ITF_ERROR;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return ITF_ERROR;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// zjisti jeho itf
			return _list->at(i).itf;
		}
	}

	// nebylo nalezeno full_id v listu
	return ITF_ERROR;
}

/**
 * @brief	Determine interface of device
 * @param	short_id	- short id
 * @retval
 */
ItfEnum_TypeDef DevList::get_itf(uint16_t short_id){

	if(!DevList::_initialized) return ITF_ERROR;

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=short_id) return ITF_ERROR;

	return _list->at(short_id).itf;

	// nebylo nalezeno short_id v listu
	return ITF_ERROR;
}

/**
 * @brief	Determine state of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
StateEnum_TypeDef DevList::get_state(char *full_id){

	if(!DevList::_initialized) return STATE_ERROR;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return STATE_ERROR;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return STATE_ERROR;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// zjisti jeho state
			return _list->at(i).state;
		}
	}

	// nebylo nalezeno full_id v listu
	return STATE_ERROR;
}

/**
 * @brief	Determine interface of connected device
 * @param	short_id	- short id
 * @retval
 */
StateEnum_TypeDef DevList::get_state(uint16_t short_id){

	if(!DevList::_initialized) return STATE_ERROR;

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=short_id) return STATE_ERROR;

	return _list->at(short_id).state;

	// nebylo nalezeno short_id v listu
	return STATE_ERROR;
}

/**
 * @brief	Determines full id at given index
 * @param	index		- index of device
 * @retval	NULL		- error
 * 			not NULL	- pointer to full id
 */
char* DevList::get_full_id_at_index(uint32_t index){

	if(!DevList::_initialized) return NULL;

	// de fakto to samé, co funkce get_full_id_at_index

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size()<=index) return NULL;

	return _list->at(index).full_id;

}

/**
 * @brief	Set state of device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char set_state(char *full_id, StateEnum_TypeDef state){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return 1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return 2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// nastavi mu state
			DevList::_list->at(i).state = state;

			return 0;
		}
	}

	// do flashky se state nenastavuje

	return 3;

}

/**
 * @brief	Set state of device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char set_state(uint16_t short_id, StateEnum_TypeDef state){

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(DevList::_list->size()<=short_id) return 1;

	DevList::_list->at(short_id).state = state;

	return 0;
}

/**
 * @brief	Check if device is saved in flash memory
 * @param	full_id		- device full_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
bool DevList::is_saved(char *full_id){

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(DevList::_list->at(i).full_id, full_id)==0){
			if(DevList::_list->at(i).saved) {
				return true;
			} else {
				return false;
			}
		}
	}

	return false;
}

/**
 * @brief	Check if device is saved in flash memory
 * @param	short		- device short_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
bool DevList::is_saved(uint16_t short_id){

	if(DevList::_list->at(short_id).saved) {
		return true;
	} else {
		return false;
	}
}

/**
 * @brief	Remove device from list
 * @param	full_id		- pointer to
 * @retval	positive	- success
 * 			<=0			- failture
 */
char DevList::remove_device(char *full_id){

	device_item_struct tmp_dev;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(DevList::_list->at(i).full_id, full_id)==0){
			// smaze i-tý prvek z RAM
			DevList::_list->erase(DevList::_list->begin() + i);
			return 1;
		}
	}

	// todo: zarizeni se musi smazat i z extmem
	// todo: extmem se prvni prohleda, jestli tam to zarizeni vubec je, aby se pripadne smazalo
	// todo: vsechny zarizeni v extmem za timto zarizenim se musi preindexovat o jedno min

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist_counter=%d\n", DevList::_extmem_device_counter);
	#endif

	// nacte ulozene zarizeni z extmem
	for(uint32_t i = 0; i<DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));

		// zarizeni nalezeno v extmem
		if(strcmp(tmp_dev.full_id, full_id)==0){
			// novy cyklus projede vsechny zarizeni od smazaneho dale a preindexuje je o 1 index min
			for(uint32_t j = i; j<(DevList::_extmem_device_counter-1); j++){
				// nacte j+1 device
				DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + (j+1)*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + (j)*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				#if DEVLIST_DEBUG_ENABLE
				ByzanceLogger::debug("extmem posunuta z %d do %d\n", j+1, j);
				#endif
			}

			DevList::_extmem_device_counter--;

			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::debug("devlist_counter=%d\n", DevList::_extmem_device_counter);
			#endif

			return 1;
		}
	}

	return 0;
}
    
/**
 * @brief	Maximum length of devlist
 * @param	none
 * @retval	Maximum length of devlist
 */
uint32_t DevList::get_list_max_size(){

	return DevList::_list->max_size();
}

/**
 * @brief	Actual devlist capacity
 * @param	none
 * @retval	Actual devlist capacity
 */
uint32_t DevList::get_list_capacity(){

	return DevList::_list->capacity();
}

/**
 * @brief	Length of devlist
 * @param	none
 * @retval	length of devlist
 */
uint32_t DevList::list_length(){

	return DevList::_list->size();
}


/**
 * @brief	Delete all devices in the list (in FLASH and also in RAM)
 * @param	none
 * @retval	none
 */
void DevList::clear_list(){
	DevList::_extmem_device_counter = 0;
	DevList::_list->clear();
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);
}

// protected funkce, kterou si devlist volá sám uvnitř
// parametrem je struktura zařízení, co se má uložit do extmem
char DevList::save_to_extmem(device_item_struct *tmp_dev){

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: zarizeni %s se prave uklada do extmem\n", tmp_dev->full_id);
	#endif

	// nacte z extmem counter zarizeni
	// zarizeni jsou uz nactene z konstruktoru, ale pro jistotu ;)
	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: current extmem_devlist_counter=%08X\n", DevList::_extmem_device_counter);
	#endif

	//todo: mohl by zkontrolovat extmem, jestli tam zarizeni nahodou neni
	// pokud by tam nebylo, tak by se nenacetlo v konstruktoru, ale stejne

	// alokuje do extmem novou polozku devlistu
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + DevList::_extmem_device_counter*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: device %s saved to extmem\n", tmp_dev->full_id);
	#endif

	// zvetsi velikost devlistu
	DevList::_extmem_device_counter++;

	// ulozi novou velikost devlistu
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: new extmem_devlist_counter=%d\n", DevList::_extmem_device_counter);
	#endif

	return DEVLIST_ERROR;
}

#endif /* defined(TARGET_BYZANCE_YODAG2) */
