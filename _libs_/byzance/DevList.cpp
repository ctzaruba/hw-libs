/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)

#include "DevList.h"

vector<device_item_struct>		*DevList::_list;
ExtMem							*DevList::_extmem;

uint32_t 						DevList::_extmem_device_counter = 0;
bool 							DevList::_initialized = 0;
Timer 							*DevList::_devlist_timer;

Mutex 							DevList::_mutex;


/**
 * @brief	DevList constructor
 * @param	Pointer to ExtMem structure
 * @retval
 */
DevList_TypeDef DevList::init(ExtMem *extmem){

	if(DevList::_initialized){
		DEVLIST_ERROR("devlist: init: reinitialising devlist\n");
		return DEVLIST_REINIT;
	}

	DEVLIST_DEBUG("sizeof(device_item_struct) = %dB\n", sizeof(device_item_struct));

	if(extmem!=NULL){
		DevList::_extmem = extmem;
	}

	/*

	// TODO: z nejakeho duvodu je EXTMEM NULL
	else {
		DEVLIST_ERROR("devlist: init: extmem is NULL\n");
		return DEVLIST_EXTMEM;
	}
	*/

	DevList::_devlist_timer = new Timer();
	_devlist_timer->start();

	device_item_struct tmp_dev;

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

	DEVLIST_DEBUG("devlist: extmem_device_counter=%d\n", DevList::_extmem_device_counter);

	/*
	 * DEVLIST OVERFLOW
	 * může to nastat např. když se smaže extmem a nastaví se tam nějaká divnohodnota
	 */
	if(DevList::_extmem_device_counter>DEV_LIST_CAPACITY) {
		DEVLIST_DEBUG("devlist: counter errror");
		return DEVLIST_OVERFLOW;
	}


	// nacte ulozene zarizeni z extmem
	for(uint32_t i = 0; i < DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
		// ulozi do vektoru
		tmp_dev.short_id		= SHORT_ID_DEV_DEF;
		tmp_dev.saved			= true;
		tmp_dev.itf 			= ITF_UNKNOWN;
		tmp_dev.state			= DEV_STATE_UNKNOWN;
		tmp_dev.timeout_cnt 	= 0;
		tmp_dev.activity_cntr 	= 0;
		tmp_dev.alias[0]		= 0;
		tmp_dev.time			= DevList::_devlist_timer->read_ms();
		DevList::_list->push_back(tmp_dev);

		DEVLIST_DEBUG("devlist: extmem device index = %d, short_id = %d, full_id = %s\n", i, tmp_dev.short_id, tmp_dev.full_id);
	}
	DEVLIST_DEBUG("devlist: init end\n");
	DevList::_initialized = true;
	return DEVLIST_OK;
}

DevList_TypeDef DevList::lock(uint32_t ms){

	osStatus status;
	status = _mutex.lock(ms);

	if(status!=osOK){
		return DEVLIST_BUSY;
	}

	return DEVLIST_OK;

}

DevList_TypeDef DevList::unlock(){

	osStatus status;
	status = _mutex.unlock();
	if(status!=osOK){
		return DEVLIST_BUSY;
	}

	return DEVLIST_OK;

}

DevList_TypeDef DevList::generate_short_id(int16_t * short_id){
	bool value;

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: generate_short_id: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (int16_t i = 0; i < DEV_LIST_CAPACITY; i++){
		DevList::exist(&value, i);
		if(!value){
			*short_id = i;
			return DEVLIST_OK;
		}
	}
	DEVLIST_DEBUG("devlist: nepodarilo se vygenerovat short id\n");
	return DEVLIST_SHORT_ID_GEN;
}


DevList_TypeDef DevList::full_id_check(const char * full_id){
	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: full_id_check: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00)
		return DEVLIST_INVALID_INPUT;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH)
		return DEVLIST_INVALID_INPUT;

	return DEVLIST_OK;
}


DevList_TypeDef DevList::add_device(int16_t * short_id, const char *full_id, const bool save){
	uint32_t 			index = 0xFFFF;
	device_item_struct 	tmp_dev;

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: add_device: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DEVLIST_DEBUG("devlist: ram size %d, max size=%d, capacity=%d\n", 	_list->size(), DEV_LIST_CAPACITY, _list->capacity());
	DEVLIST_DEBUG("devlist: add %s\n", full_id);


	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH] != 0x00){
		DEVLIST_ERROR("devlist: chybi terminacni nula\n");
		return DEVLIST_INVALID_INPUT;
	}

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id) != FULL_ID_LENGTH) {
		DEVLIST_ERROR("devlist: blba delka\n");
		return DEVLIST_INVALID_INPUT;
	}


	// Nasypu do docasne promenne vychozi hodnoty.
	tmp_dev.itf				= ITF_UNKNOWN;
	tmp_dev.state			= DEV_STATE_UNKNOWN;
	tmp_dev.timeout_cnt		= 0;
	tmp_dev.activity_cntr	= 0;
	tmp_dev.time			= 0;
	tmp_dev.alias[0]		= 0;
	tmp_dev.full_id[0]		= 0;
	tmp_dev.saved			= 0;
	tmp_dev.short_id		= SHORT_ID_DEV_DEF;


	// Projedu si list a hledam tam prvek podle Full ID.
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			index = i;	// Ulozim si i index prvku.
			DEVLIST_DEBUG("devlist: full id nalezeno indexu %d\n", index);
			break;
		}
	}

	// Moznost A: Polozka s danym Full ID v listu vubec neni, vytvorim novou a pridelim ji Short ID.
	if(index == 0xFFFF){
		DEVLIST_DEBUG("devlist: device neni jeste v listu\n");

		// Nakopiruju si Full ID.
		strcpy(tmp_dev.full_id, full_id);

		// Nastavim flag ulozeni do FLASH.
		tmp_dev.saved = (save == true ? 1 : 0);

		// Poresim ukladani na FLASH.
		if(save){
			DEVLIST_DEBUG("devlist: zarizeni %s se BUDE ukladat do extmem\n", full_id);
			save_to_extmem(&tmp_dev);	// Prepise prvek do FLASH pameti.
		}

		// Short ID pridelim prvni jeste nepouzite.
		if(DevList::generate_short_id(&(tmp_dev.short_id)) != DEVLIST_OK){
			return DEVLIST_SHORT_ID_GEN;
		}

		// Ted jeste vrazim novy prvek do vectoru v RAMce.
		DevList::_list->push_back(tmp_dev);

	// Moznost B: Polozka s danym Full ID ve vectoru uz je, budu resit jen upravy.
	}else{
		DEVLIST_DEBUG("devlist: device uz je v listu\n");

		// Polozka ma Full ID, ale je bez Short ID -> pridelim Short ID.
		if(_list->at(index).short_id == SHORT_ID_DEV_DEF){
			// Short ID pridelim prvni jeste nepouzite.
			if(DevList::generate_short_id(&(_list->at(index).short_id)) != DEVLIST_OK){
				return DEVLIST_SHORT_ID_GEN;
			}
		}

		// Pokud nebyl ulozeny a chci ho ted ulozit, ulozim ho.
		if((_list->at(index).saved == 0) && (save == true)){
			DEVLIST_DEBUG("devlist: zarizeni %s se BUDE ukladat do extmem\n", full_id);
			_list->at(index).saved = 1; 		// Nastavim flag ulozeni do FLASH.
			save_to_extmem(&_list->at(index));	// Prepise prvek do FLASH pameti.
		}

		// Upraveny prvek si vykopiruju.
		tmp_dev = _list->at(index);
	}



	// Naplnim navratovou hodnotu vysledkem.
	if (short_id != NULL){
		*short_id = tmp_dev.short_id;
	}

	DEVLIST_DEBUG("devlist: end state=0x%0X\n", tmp_dev.state);
	return DEVLIST_OK;
}



/**
 * @brief	Check if device exists in RAM
 * @param	full_id		- device full id
 * @retval
 */
DevList_TypeDef DevList::exist(bool * found, const char *full_id){
	DevList_TypeDef validation;

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: exist: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			*found = true;
			return DEVLIST_OK;
		}
	}

	*found = false;
	return DEVLIST_OK;
}

/**
 * @brief	Check if device exists in RAM
 * @param	short_id	- device short_id
 * @retval
 */
DevList_TypeDef DevList::exist(bool * found, const int16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: exist: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s short id v parametru
		if(_list->at(i).short_id == short_id){
			*found = true;
			return DEVLIST_OK;
		}
	}

	*found = false;
	return DEVLIST_OK;
}

/**
 * @brief	Get short id for given full id
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
DevList_TypeDef DevList::get_short_id(int16_t * short_id, const char *full_id){
	DevList_TypeDef validation;

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_short_id: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			*short_id = _list->at(i).short_id;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

DevList_TypeDef DevList::get_ip_addr(uint8_t * ip, const char *full_id){
	DevList_TypeDef validation;

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_short_id: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			memcpy(ip,_list->at(i).ip_addr,16);
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

DevList_TypeDef DevList::set_ip_addr(uint8_t * ip, const char *full_id){
	DevList_TypeDef validation;

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_short_id: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			memcpy(_list->at(i).ip_addr,ip,16);
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

DevList_TypeDef DevList::get_short_id_at_index(int16_t * short_id, const uint16_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_short_id_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	if(short_id == NULL){
		return DEVLIST_INVALID_INPUT;
	}

	*short_id = _list->at(index).short_id;
	return DEVLIST_OK;
}




/**
 * Funkce operuje s pointerem na pointer - predavam adresu Full ID primo v dev listu.
 *
 * @brief	Get full id for given short id
 * @param	short_id- short id of requested device
 * @retval
 */
DevList_TypeDef DevList::get_full_id(char **full_id, const int16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_full_id: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			*full_id = _list->at(i).full_id;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Determine alias of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @param	alias - alias
 * @retval
 */
DevList_TypeDef	DevList::get_alias(char *alias, char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_alias: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			if(_list->at(i).alias[0] == 0x00){
				strcpy(alias, "unknown");
			} else {
				strcpy(alias, _list->at(i).alias);
			}
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;
}

/**
 * @brief	Determine alias of device
 * @param	short_id - pointer to full_id array (24 characters)
 * @param	alias - alias
 * @retval
 */
DevList_TypeDef	DevList::get_alias(char *alias, uint16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_alias: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			if(_list->at(i).alias == NULL){
				strcpy(alias, "unknown");
			} else {
				strcpy(alias, _list->at(i).alias);
			}
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

DevList_TypeDef	DevList::set_alias(const char *full_id, char *alias){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_alias: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			strcpy(DevList::_list->at(i).alias, alias);	// nastavi mu interface
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

DevList_TypeDef	DevList::set_alias(const int16_t short_id, char *alias){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_alias: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			strcpy(_list->at(i).alias, alias);
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Determine interface of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
DevList_TypeDef DevList::get_itf(ItfEnum_TypeDef * itf, const char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_itf: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			*itf = _list->at(i).itf;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Determine interface of device
 * @param	short_id	- short id
 * @retval
 */
DevList_TypeDef DevList::get_itf(ItfEnum_TypeDef * itf, const int16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_itf: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			*itf = _list->at(i).itf;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}



/**
 * @brief	Determine interface of device
 * @param	short_id	- short id
 * @retval
 */
DevList_TypeDef DevList::get_itf_at_index(ItfEnum_TypeDef * itf, const uint16_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_itf_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	if(itf == NULL){
		return DEVLIST_INVALID_INPUT;
	}

	*itf = _list->at(index).itf;
	return DEVLIST_OK;
}

/**
 * @brief	Set interface of device
 * @param	full_id		- pointer to full id array
 * @param	itf			- given interace
 * @retval
 */
DevList_TypeDef DevList::set_itf(const char *full_id, const ItfEnum_TypeDef itf){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_itf: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			DevList::_list->at(i).itf = itf;	// nastavi mu interface
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


/**
 * @brief	Set interface of device
 * @param	full_id		- pointer to full id array
 * @param	itf			- given interface
 * @retval	==0			- ok
 * 			!=0			- error code
 */
DevList_TypeDef DevList::set_itf(const int16_t short_id, const ItfEnum_TypeDef itf){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_itf: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			_list->at(i).itf = itf;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}



/**
 * @brief	Determine state of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
DevList_TypeDef DevList::get_state(StateEnum_TypeDef * state, const char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_state: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			*state = _list->at(i).state;	// zjisti jeho state
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Determine interface of connected device
 * @param	short_id	- short id
 * @retval
 */
DevList_TypeDef DevList::get_state(StateEnum_TypeDef * state, const int16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_state: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			*state = _list->at(i).state;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


/**
 * @brief	Determine interface of connected device
 * @param	short_id	- short id
 * @retval
 */
DevList_TypeDef DevList::get_state_at_index(StateEnum_TypeDef * state, const uint16_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_state_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	if(state == NULL){
		return DEVLIST_INVALID_INPUT;
	}

	*state = _list->at(index).state;
	return DEVLIST_OK;
}

/**
 * @brief	Set state of device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval
 */
DevList_TypeDef DevList::set_state(const char *full_id, const StateEnum_TypeDef state){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_state: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		DEVLIST_ERROR("devlist: set_state - full_id_check FAILED (%d)\n", validation);
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			DevList::_list->at(i).state = state;
			DEVLIST_DEBUG("devlist: set_state=0x%0X\n", state);
			return DEVLIST_OK;
		}
	}
	DEVLIST_DEBUG("devlist: set state: device not found\n", state);
	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Set state of device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval
 */
DevList_TypeDef DevList::set_state(const int16_t short_id, const StateEnum_TypeDef state){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_state: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			_list->at(i).state = state;
			DEVLIST_DEBUG("devlist: set_state=0x%0X\n", state);
			return DEVLIST_OK;
		}
	}
	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


DevList_TypeDef DevList::set_state_at_index(const uint16_t index, const StateEnum_TypeDef state){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_state_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	_list->at(index).state = state;
	return DEVLIST_OK;
}


/**
 * @brief	Determine state of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
DevList_TypeDef DevList::get_timeout_cnt(unsigned char * cnt, const char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_timeout_cnt: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			*cnt = _list->at(i).timeout_cnt;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Determine timeout counter of connected device
 * @param	short_id	- short id
 * @retval
 */
DevList_TypeDef DevList::get_timeout_cnt(unsigned char * cnt, int16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_timeout_cnt: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			*cnt = _list->at(i).timeout_cnt;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


/**
 * @brief	Determine state of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval
 */
DevList_TypeDef DevList::increase_timeout_cnt(const char *full_id, const unsigned char value){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: increase_timeout_cnt: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			DevList::_list->at(i).timeout_cnt += value;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
DevList_TypeDef DevList::increase_timeout_cnt(const int16_t short_id, const unsigned char value){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: increase_timeout_cnt: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id == short_id){
			_list->at(i).timeout_cnt += value;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
DevList_TypeDef DevList::set_timeout_cnt(const char *full_id, const unsigned char value){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_timeout_cnt: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			DevList::_list->at(i).timeout_cnt = value;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}
/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
DevList_TypeDef DevList::set_timeout_cnt(const int16_t short_id, const unsigned char value){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_timeout_cnt: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id == short_id){
			_list->at(i).timeout_cnt = value;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}




DevList_TypeDef DevList::set_activity_cntr(const char *full_id, const unsigned char cntr){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_activity_cntr: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;
	DEVLIST_DEBUG("Set Act_cntr=%d, full=%s\n", cntr, full_id);


	if(!DevList::_initialized) return DEVLIST_NOT_INIT;


	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			DevList::_list->at(i).activity_cntr = cntr;
			DEVLIST_DEBUG("Set Act_cntr=%d\n", cntr);
			return DEVLIST_OK;
		}
	}
	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


/**
 * @brief	Check if device is saved in flash memory
 * @param	short		- device short_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
DevList_TypeDef DevList::set_activity_cntr_at_index(const uint16_t index, const unsigned char cntr){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_activiti_cntr_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	//ByzanceLogger::log("Set Act_cntr=%d, short_id=%d\n", cntr, index);

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	_list->at(index).activity_cntr = cntr;
	DEVLIST_DEBUG("Set Act_cntr=%d\n", cntr);
	return DEVLIST_OK;
}



DevList_TypeDef DevList::get_activity_cntr(unsigned char * cntr, const char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_activity_cntr: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			*cntr = DevList::_list->at(i).activity_cntr;
			DEVLIST_DEBUG("Get Act_cntr=%d\n", *cntr);
			return DEVLIST_OK;
		}
	}
	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}


/**
 * @brief	Check if device is saved in flash memory
 * @param	short		- device short_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
DevList_TypeDef DevList::get_activity_cntr_at_index(unsigned char * cntr, const uint16_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_activity_cntr_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	if(cntr == NULL){
		return DEVLIST_INVALID_INPUT;
	}

	*cntr = _list->at(index).activity_cntr;
	DEVLIST_DEBUG("Get Act_cntr=%d\n", *cntr);
	return DEVLIST_OK;
}


DevList_TypeDef DevList::set_time_at_index(const uint16_t index, int32_t time){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: set_time_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu


	_list->at(index).time = time;
	return DEVLIST_OK;
}


DevList_TypeDef DevList::get_time_at_index(int32_t * time, const uint16_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_time_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu


	*time = _list->at(index).time;
	return DEVLIST_OK;
}


/**
 * @brief	Check if device is saved in flash memory
 * @param	full_id		- device full_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
DevList_TypeDef DevList::is_saved(bool * saved, const char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: is_saved: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			*saved = DevList::_list->at(i).saved == 1 ? true : false;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}

/**
 * @brief	Check if device is saved in flash memory
 * @param	short		- device short_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
DevList_TypeDef DevList::is_saved(bool * saved, const int16_t short_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: is_saved: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			*saved = _list->at(i).saved == 1 ? true : false;
			return DEVLIST_OK;
		}
	}

	return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu
}



/**
 * @brief	Check if device is saved in flash memory
 * @param	short		- device short_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
DevList_TypeDef DevList::is_saved_at_index(bool * saved, const uint16_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: is_saved_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	if(saved == NULL){
		return DEVLIST_INVALID_INPUT;
	}

	*saved = _list->at(index).saved == 1 ? true : false;
	return DEVLIST_OK;
}



/**
 * @brief	Determines full id at given index
 * @param	index		- index of device
 * @retval	NULL		- error
 * 			not NULL	- pointer to full id
 */
DevList_TypeDef DevList::get_full_id_at_index(char ** full_id, const uint32_t index){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_full_id_at_index: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return DEVLIST_INVALID_DEVICE;	// nebylo nalezeno dane id v listu

	if(full_id == NULL){
		return DEVLIST_INVALID_INPUT;
	}

	*full_id = _list->at(index).full_id;
	return DEVLIST_OK;
}

/**
 * @brief	Remove device from list
 * @param	full_id		- pointer to
 * @retval	positive
 */
DevList_TypeDef DevList::remove_device(const char *full_id, bool from_ram, bool from_flash){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: remove_device: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList_TypeDef validation;

	if((validation = full_id_check(full_id)) != DEVLIST_OK){
		return validation;
	}

	// smaze i-tý prvek z RAM, pokud tam je
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){

			if(from_flash){
				char rc = 0;
				// smaze i-tý prvek z FLASH, pokud tam je
				if(DevList::_list->at(i).saved){
					rc = DevList::remove_from_extmem(full_id);
					if(rc){
						return DEVLIST_ERROR;
					}
					// Pri mazani z Flash si updatu flag, ze je smazane.
					DevList::_list->at(i).saved = 0;
				}
			}

			// smaze i-tý prvek z RAM
			if (from_ram){
				DevList::_list->erase(DevList::_list->begin() + i);
			}

			return DEVLIST_OK;

		// tohle zarizeni neni to, co hledam
		} else {
			DEVLIST_DEBUG("aktualne mam %s, ale hledam %s\n", DevList::_list->at(i).full_id, full_id);
		}
	}

	// zarizeni neexistovalo
	return DEVLIST_INVALID_DEVICE;
}

DevList_TypeDef DevList::remove_device(const char *full_id){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: remove_device: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	return DevList::remove_device(full_id, true, true);
}


    
/**
 * @brief	Maximum length of devlist
 * @param	none
 * @retval	Maximum length of devlist
 */
uint32_t DevList::get_list_max_size(){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_list_max_size: devlist is not initialised\n");
		return 0;
	}

	return DevList::_list->max_size();
}

/**
 * @brief	Actual devlist capacity
 * @param	none
 * @retval	Actual devlist capacity
 */
uint32_t DevList::get_list_capacity(){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_list_capacity: devlist is not initialised\n");
		return 0;
	}

	return DevList::_list->capacity();
}

/**
 * @brief	Length of devlist saved in RAM
 * @param	none
 * @retval	length of devlist
 */
uint32_t DevList::get_list_length(){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_list_lenght: devlist is not initialised\n");
		return 0;
	}

	return _list->size();
}

/**
 * @brief	Docasna funkce pro kontrolu
 * @param	none
 * @retval	length of devlist
 */
uint32_t DevList::get_list_length_flash(){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: get_list_lenght_flash: devlist is not initialised\n");
		return 0;
	}

	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	return DevList::_extmem_device_counter;
}



/**
 * @brief	Delete all devices in the list (in FLASH and also in RAM)
 * @param	none
 * @retval	none
 */
void DevList::clear_list(){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: clear_list: devlist is not initialised\n");
		return;
	}

	DevList::_extmem_device_counter = 0;
	DevList::_list->clear();
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);
}

// protected funkce, kterou si devlist volá sám uvnitř
// parametrem je struktura zařízení, co se má uložit do extmem
char DevList::save_to_extmem(device_item_struct *dev){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: save_to_extmem: devlist is not initialised\n");
		return 0;
	}

	// nacte z extmem counter zarizeni
	// zarizeni jsou uz nactene z konstruktoru, ale pro jistotu ;)
	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
	DEVLIST_DEBUG("Chci do extmem pridat toto:\n");
	DEVLIST_DEBUG("%s, itf = %d, state = %d\n", dev->full_id, dev->itf, dev->state);

	device_item_struct read_dev;

	DEVLIST_DEBUG("devlist: budeme ukladat do extmem, kde je pred operaci %d zarizeni\n", DevList::_extmem_device_counter);
	for(uint32_t i = 0; i < DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &read_dev, sizeof(device_item_struct));
		DEVLIST_DEBUG("%03d - %s, itf = %d, state = %d\n", i, read_dev.full_id, read_dev.itf, read_dev.state);
	}
	#endif

	//todo: mohl by zkontrolovat extmem, jestli tam zarizeni nahodou neni
	// pokud by tam nebylo, tak by se nenacetlo v konstruktoru, ale stejne

	device_item_struct tmp_dev;

	memcpy(&tmp_dev, dev, sizeof(device_item_struct));

	tmp_dev.itf 			= ITF_UNKNOWN;
	tmp_dev.short_id 		= SHORT_ID_DEV_DEF;
	tmp_dev.saved			= 1;
	tmp_dev.state			= DEV_STATE_UNKNOWN;
	tmp_dev.timeout_cnt 	= 0;

	DEVLIST_DEBUG("Before save\n");
	// alokuje do extmem novou polozku devlistu
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + DevList::_extmem_device_counter*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));

	DEVLIST_DEBUG("Aftersave\n");

	DEVLIST_DEBUG("devlist: device %s saved to extmem\n", dev->full_id);

	// zvetsi velikost devlistu
	DevList::_extmem_device_counter++;

	// ulozi novou velikost devlistu
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
	DEVLIST_DEBUG("devlist:po operaci je v extmem techto %d zarizeni\n", DevList::_extmem_device_counter);
	for(uint32_t i = 0; i < DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &read_dev, sizeof(device_item_struct));
		DEVLIST_DEBUG("%03d - %s, itf = %d, state = %d\n", i, read_dev.full_id, read_dev.itf, read_dev.state);
	}
#endif

	return DEVLIST_ERROR;
}

// protected funkce, kterou si devlist volá sám uvnitř
// parametrem je struktura zařízení, co se má uložit do extmem
// return 0==Ok
// return !=0 neni ok

char DevList::remove_from_extmem(const char *full_id){
	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: remove_from_extmem: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
	int16_t	short_id;

	DEVLIST_DEBUG("devlist: budu mazat z extmem zarizeni s Full ID %s\n", full_id);
	DEVLIST_DEBUG("devlist: ve flashce jsou pred smazanim nasledujici %d zarizeni\n", DevList::_extmem_device_counter);
	for(uint32_t k = 0; k<DevList::_extmem_device_counter; k++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + k*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
		get_short_id(&short_id, tmp_dev.full_id);
		DEVLIST_DEBUG("Index = %03d, short id=0x%04X: %s\n", k, short_id, tmp_dev.full_id);
	}
#endif


	// nacte ulozene zarizeni z extmem
	device_item_struct tmp_dev;
	for(uint32_t i = 0; i<DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));

		// zarizeni nalezeno v extmem
		if(strcmp(tmp_dev.full_id, full_id)==0){

			// aktualizuje se extmem device counter
			DevList::_extmem_device_counter--;
			DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

			uint32_t j = i;

			// pokud je counter nenulovy (po smazani zbyl aspon jeden prvek)
			// tak se nasledujici prvky preindexujou o jedno niz
			while(j<DevList::_extmem_device_counter){
				//ByzanceLogger::info("i=%d, j=%d\n", i, j);
				// nacte j+1 device
				DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + (j+1)*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + (j)*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				DEVLIST_DEBUG("devlist: extmem posunuta z %d do %d\n", j + 1, j);
				j++;
			}

#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
			DEVLIST_DEBUG("devlist: ve flashce jsou po smazani nasledujici %d zarizeni\n", DevList::_extmem_device_counter);
			for(uint32_t k = 0; k<DevList::_extmem_device_counter; k++){
				DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + k*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				DEVLIST_DEBUG("%03d - %s\n", k, tmp_dev.full_id);
			}
#endif
			return 0;
		} else {
			DEVLIST_DEBUG("devlist: (%d) %s!=%s \n", i, tmp_dev.full_id, full_id);
		}
	}
	DEVLIST_DEBUG("devlist: ve flashce se prvek %s nenasel \n", full_id);
	return 0;
}




DevList_TypeDef DevList::print_state_list(StateEnum_TypeDef temp_state, char * string_state){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: print_state_list: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

	switch (temp_state) {
		case DEV_STATE_UNKNOWN:
			strcpy(string_state, "UNKNOWN");
			break;
		case DEV_STATE_DISCONNECTED:
			strcpy(string_state, "DISCONNECTED");
			break;
		case DEV_STATE_ALIVE:
			strcpy(string_state, "ALIVE");
			break;
		case DEV_STATE_ENUMERATED:
			strcpy(string_state, "ENUMERATED");
			break;
		case DEV_STATE_TIMEOUT:
			strcpy(string_state, "TIMEOUT");
			break;
		case DEV_STATE_DEAD:
			strcpy(string_state, "DEAD");
			break;
		case DEV_STATE_REMOVE:
			strcpy(string_state, "REMOVE");
			break;
		case DEV_STATE_ADD:
			strcpy(string_state, "ADD");
			break;
		case DEV_STATE_ERROR:
			strcpy(string_state, "ERROR");
			break;
		default:
			break;
	}

	return DEVLIST_OK;
}



DevList_TypeDef DevList::print(void){

	if(!DevList::_initialized){
		DEVLIST_ERROR("devlist: print: devlist is not initialised\n");
		return DEVLIST_NOT_INIT;
	}

#if DEVLIST_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
	char					*temp_full_id_ptr;
	int16_t					temp_short_id;
	ItfEnum_TypeDef 		temp_it;
	StateEnum_TypeDef 		temp_state;
	bool					temp_saved;
	char 					string_state[25];
	unsigned char			activity;


	DEVLIST_LOG("Device list length = %d\n", DevList::get_list_length());

	for(uint8_t i = 0; i < DevList::get_list_length(); i++){
		DevList::get_full_id_at_index(&temp_full_id_ptr, i);
		DevList::get_short_id(&temp_short_id, temp_full_id_ptr);
		DevList::get_itf(&temp_it, temp_short_id);
		DevList::get_state(&temp_state, temp_short_id);
		DevList::is_saved(&temp_saved, temp_short_id);
		DevList::get_activity_cntr(&activity, temp_full_id_ptr);

		print_state_list(temp_state, string_state);

		DEVLIST_LOG("[%2d] 0x%03X   %s %-9s  saved=%d %-12s (0x%02X), act_cntr=%d\n",
				i,
				temp_short_id,
				temp_full_id_ptr,
				temp_it == ITF_RS485 ? "ITF_RS485" : ( temp_it == ITF_NRF ? "ITF_NRF" : "ITF_ERR"),
				temp_saved,
				string_state,
				temp_state,
				activity);
	}
#endif

	return DEVLIST_OK;
}

#endif /* defined(TARGET_BYZANCE_YODAG2) */




