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
	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("sizeof(device_item_struct) = %dB\n", sizeof(device_item_struct));
	#endif

	if(DevList::_initialized) return DEVLIST_NOT_INIT;

	if(extmem!=NULL){
		DevList::_extmem = extmem;
	}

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

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: extmem_device_counter=%d\n", DevList::_extmem_device_counter);
	#endif

	/*
	 * DEVLIST OVERFLOW
	 * může to nastat např. když se smaže extmem a nastaví se tam nějaká divnohodnota
	 */
	if(DevList::_extmem_device_counter>DEV_LIST_CAPACITY) return DEVLIST_OVERFLOW;

	// nacte ulozene zarizeni z extmem
	for(uint32_t i = 0; i < DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
		// ulozi do vektoru
		tmp_dev.short_id	= -1;
		tmp_dev.saved		= true;
		tmp_dev.itf 		= ITF_UNKNOWN;
		tmp_dev.state		= STATE_UNKNOWN;
		tmp_dev.timeout_cnt = 0;
		DevList::_list->push_back(tmp_dev);

		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: extmem device index = %d, short_id = %d, full_id = %s\n", i, tmp_dev.short_id, tmp_dev.full_id);
		#endif
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::debug("devlist: init end\n");
	#endif

	DevList::_initialized = true;

	return DEVLIST_OK;
}


int16_t DevList::generate_short_id(void){
	if(!DevList::_initialized) return -2;

	for (int16_t i = 0; i < DEV_LIST_CAPACITY; i++){
		if(!DevList::exist(i)){
			return i;
		}
	}
	return -1;
}


int16_t DevList::add_device(const char *full_id, bool save){
	uint32_t 			index = -1;
	device_item_struct 	tmp_dev;

	if(!DevList::_initialized) return DEVLIST_NOT_INIT;

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist: ram size %d, max size=%d, capacity=%d\n", 	_list->size(), DEV_LIST_CAPACITY, _list->capacity());
	ByzanceLogger::info("devlist: snazim se pridat zarizeni %s\n", full_id);
	#endif


	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH] != 0x00){
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: chybi terminacni nula\n");
		#endif
		return -1;
	}

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id) != FULL_ID_LENGTH) {
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: blba delka\n");
		#endif
		return -2;
	}


	// Nasypu do docasne promenne vychozi hodnoty.
	tmp_dev.itf			= ITF_UNKNOWN;
	tmp_dev.state		= STATE_UNKNOWN;
	tmp_dev.timeout_cnt	= 0;
	tmp_dev.short_id	= -1;


	// Projedu si list a hledam tam prvek podle Full ID.
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			index = i;	// Ulozim si i index prvku.
			break;
		}
	}

	// Moznost A: Polozka s danym Full ID v listu vubec neni, vytvorim novou a pridelim ji Short ID.
	if(index == -1){
		// Nakopiruju si Full ID.
		strcpy(tmp_dev.full_id, full_id);

		// Nastavim flag ulozeni do FLASH.
		tmp_dev.saved = (save == true ? 1 : 0);

		// Short ID pridelim prvni jeste nepouzite.
		tmp_dev.short_id = DevList::generate_short_id();

		// Kontrola chyb. stavu - nemel by vubec nastat, ale co kdyby.
		if(tmp_dev.short_id	< 0){
			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::info("devlist: nepodarilo se vygenerovat short id\n");
			#endif
			return -3;
		}

		// Ted jeste vrazim novy prvek do vectoru v RAMce.
		DevList::_list->push_back(tmp_dev);

	// Moznost B: Polozka s danym Full ID ve vectoru uz je, budu resit jen upravy.
	}else{
		// Polozka ma Full ID, ale je bez Short ID -> pridelim Short ID.
		if(_list->at(index).short_id == -1){
			// Short ID pridelim prvni jeste nepouzite.
			_list->at(index).short_id = DevList::generate_short_id();

			// Kontrola chyb. stavu - nemel by vubec nastat, ale co kdyby.
			if(_list->at(index).short_id < 0){
				#if DEVLIST_DEBUG_ENABLE
				ByzanceLogger::info("devlist: nepodarilo se vygenerovat short id\n");
				#endif
				return -4;
			}
		}

		// Nastavim flag ulozeni do FLASH.
		_list->at(index).saved = (save == true ? 1 : 0);

		// Upraveny prvek si vykopiruju.
		tmp_dev = _list->at(index);
	}


	// Poresim ukladani na FLASH.
	if(save){
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: zarizeni %s se BUDE ukladat do extmem\n", full_id);
		#endif

		save_to_extmem(&tmp_dev);	// Prepise prvek do FLASH pameti.

	}
	return tmp_dev.short_id;
}
/**
 * @brief	Add new device to DevList
 * @param	full_id	- pointer to full_id array (24 characters)
 * @param	save	- save to flash or not
 * @param	itf		- interface number
 * @retval	< 0		- error
 * 			>=0 	- short ID
 */
int16_t DevList::add_device_OLD(const char *full_id, bool save){
	if(!DevList::_initialized) return DEVLIST_NOT_INIT;

	int16_t short_id = 0;

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist: ram size %d, max size=%d, capacity=%d\n", 	_list->size(), DEV_LIST_CAPACITY, _list->capacity());
	ByzanceLogger::info("devlist: snazim se pridat zarizeni %s\n", full_id);
	#endif


	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH] != 0x00){
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: chybi terminacni nula\n");
		#endif
		return -1;
	}

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id) != FULL_ID_LENGTH) {
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: blba delka\n");
		#endif
		return -2;
	}

	// TODO: pokud je ve flashce víc zařízení než DEV_LIST_CAPACITY
	// vyhodím chybu

	/*
	 * zařízení zatím v listu už existuje
	 * přidání vrátí jeho short id a aktualizuje interface
	 * pokud zařízení nebylo uloženo a chci ho ulozit, tak ho uloží
	 */
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){

			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::info("devlist: zarizeni %s existuje na indexu %d\, short_id=0x%04X\n", full_id, i, _list->at(i).short_id);
			#endif

			// tu se ulozi do extmem, pokud nebylo ulozeno a ma se ulozit
			if((_list->at(i).saved == 0) && (save)){
				// pokud zařízení v listu existovalo
				// a nebylo uložené, tak se tu uloží
				_list->at(i).saved			= save;

				#if DEVLIST_DEBUG_ENABLE
				ByzanceLogger::info("devlist: bude se ukladat do flashky\n");
				#endif
				DevList::save_to_extmem(&DevList::_list->at(i));
			}

			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::info("devlist: save v RAM nastaven na = %d\n", save);
			#endif

			return DevList::_list->at(i).short_id;	// Vraci se short ID.
		}
	}

	/*
	 * zařízení zatím v listu neexistuje - budu vytvářet nové
	 */

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist: zarizeni %s zatim v RAM neexistuje\n", full_id);
	#endif

	short_id = DevList::_list->size();

	// vytvori se zarizeni
	device_item_struct tmp_dev;

	strcpy(tmp_dev.full_id, full_id);
	tmp_dev.itf			= ITF_UNKNOWN;
	tmp_dev.state		= STATE_UNKNOWN;
	tmp_dev.timeout_cnt	= 0;

	if(save){
		tmp_dev.saved	= 1;
	} else {
		tmp_dev.saved	= 0;
	}

	// prida nove vznikly device do RAM do vektoru
	DevList::_list->push_back(tmp_dev);

	if(save){
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: zarizeni %s se BUDE ukladat do extmem\n", full_id);
		#endif
		// prida nove vznikly device do extmem
		save_to_extmem(&tmp_dev);

	} else {
		#if DEVLIST_DEBUG_ENABLE
		ByzanceLogger::info("devlist: zarizeni %s se NEBUDE ukladat do extmem\n", full_id);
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
bool DevList::exist(const char *full_id){
	if(!DevList::_initialized) return false;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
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
bool DevList::exist(int16_t short_id){
	if(!DevList::_initialized) return false;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s short id v parametru
		if(_list->at(i).short_id == short_id){
			return true;
		}
	}

	return false;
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
	for(uint32_t i = 0; i < _list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(_list->at(i).full_id, full_id) == 0){
			return _list->at(i).short_id;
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
char* DevList::get_full_id(int16_t short_id){
	if(!DevList::_initialized) return NULL;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			return _list->at(i).full_id;
		}
	}
	return NULL;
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
	for(uint32_t i = 0; i < _list->size(); i++){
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
ItfEnum_TypeDef DevList::get_itf(int16_t short_id){
	if(!DevList::_initialized) return ITF_ERROR;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			return _list->at(i).itf;
		}
	}

	// nebylo nalezeno short_id v listu
	return ITF_ERROR;
}


/**
 * @brief	Set interface of device
 * @param	full_id		- pointer to full id array
 * @param	itf			- given interace
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::set_itf(const char *full_id, ItfEnum_TypeDef itf){
	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return 1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return 2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// nastavi mu state
			DevList::_list->at(i).itf = itf;
			return 0;
		}
	}
	return 3;
}


/**
 * @brief	Set interface of device
 * @param	full_id		- pointer to full id array
 * @param	itf			- given interface
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::set_itf(int16_t short_id, ItfEnum_TypeDef itf){
	if(!DevList::_initialized) return 1;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			_list->at(i).itf = itf;
			return 0;
		}
	}
	return 2;
}



/**
 * @brief	Determine state of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
StateEnum_TypeDef DevList::get_state(const char *full_id){

	if(!DevList::_initialized) return STATE_ERROR;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return STATE_ERROR;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return STATE_ERROR;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i = 0; i < _list->size(); i++){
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
StateEnum_TypeDef DevList::get_state(int16_t short_id){

	if(!DevList::_initialized) return STATE_ERROR;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			return _list->at(i).state;
		}
	}

	// nebylo nalezeno short_id v listu
	return STATE_ERROR;
}


/**
 * @brief	Set state of device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::set_state(const char *full_id, StateEnum_TypeDef state){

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
char DevList::set_state(int16_t short_id, StateEnum_TypeDef state){
	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			_list->at(i).state = state;
			return 0;
		}
	}
	return 1;
}

/**
 * @brief	Determine state of device
 * @param	full_id	- pointer to full_id array (24 characters)
 * @retval
 */
char DevList::get_timeout_cnt(const char *full_id){

	if(!DevList::_initialized) return 0xFD;

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return 0xFE;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return 0xFF;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// zjisti jeho state
			return _list->at(i).timeout_cnt;
		}
	}

	// nebylo nalezeno full_id v listu
	return 0xFF;
}

/**
 * @brief	Determine timeout counter of connected device
 * @param	short_id	- short id
 * @retval
 */
char DevList::get_timeout_cnt(int16_t short_id){

	if(!DevList::_initialized) return 0xFE;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			return _list->at(i).timeout_cnt;
		}
	}

	// nebylo nalezeno short_id v listu
	return 0xFF;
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
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::increase_timeout_cnt(const char *full_id, char value){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return 1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return 2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// nastavi mu state
			DevList::_list->at(i).timeout_cnt += value;

			return 0;
		}
	}

	// do flashky se state nenastavuje

	return 3;
}

/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::increase_timeout_cnt(int16_t short_id, char value){
	if(!DevList::_initialized) return 1;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			_list->at(i).timeout_cnt += value;
			return 0;
		}
	}

	return 2;
}


/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::set_timeout_cnt(const char *full_id, char cnt){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return 1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return 2;

	// prohleda, jestli uz prvek v listu existuje
	for(uint32_t i=0; i<DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strncmp(DevList::_list->at(i).full_id, full_id, FULL_ID_LENGTH) == 0){
			// nastavi mu state
			DevList::_list->at(i).timeout_cnt = cnt;

			return 0;
		}
	}

	// do flashky se state nenastavuje

	return 3;
}

/**
 * @brief	Set timeout counter of the device
 * @param	full_id		- pointer to full id array
 * @param	state		- given state
 * @retval	==0			- ok
 * 			!=0			- error code
 */
char DevList::set_timeout_cnt(int16_t short_id, char cnt){
	if(!DevList::_initialized) return 1;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			_list->at(i).timeout_cnt = cnt;
			return 0;
		}
	}

	return 2;
}

/**
 * @brief	Check if device is saved in flash memory
 * @param	full_id		- device full_id
 * @retval	true		- is saved
 * 			false		- is not saved or doesn't exist
 */
bool DevList::is_saved(const char *full_id){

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
bool DevList::is_saved(int16_t short_id){
	if(!DevList::_initialized) return false;

	for (uint32_t i = 0; i < _list->size(); i++){
		if(_list->at(i).short_id  == short_id){
			return _list->at(i).saved == 1 ? true : false;
		}
	}
	return false;
}

/**
 * @brief	Determines full id at given index
 * @param	index		- index of device
 * @retval	NULL		- error
 * 			not NULL	- pointer to full id
 */
char* DevList::get_full_id_at_index(uint32_t index){
	if(!DevList::_initialized) return NULL;

	// list je kratší, než index, který požaduju
	// pokud je list délky 5, můžu vrátit max index 4
	if(_list->size() <= index) return NULL;

	return _list->at(index).full_id;

}

/**
 * @brief	Remove device from list
 * @param	full_id		- pointer to
 * @retval	positive	- success
 * 			==0			- ok
 * 			!=0			- error code
 */
char DevList::remove_device(const char *full_id){

	// pokud nemá full_id terminační nulu, vyhodí to chybu, aby následující funkce nepřetekla
	if(full_id[FULL_ID_LENGTH]!=0x00) return -1;

	// full_id není délky FULL_ID_LENGTH
	if(strlen(full_id)!=FULL_ID_LENGTH) return -2;

	// smaze i-tý prvek z RAM, pokud tam je
	for(uint32_t i=0; i < DevList::_list->size(); i++){
		// porovná i-tý prvek vektoru s full_id v parametru
		if(strcmp(DevList::_list->at(i).full_id, full_id) == 0){

			char rc = 0;
			// smaze i-tý prvek z FLASH, pokud tam je
			if(DevList::_list->at(i).saved){
				rc = DevList::remove_from_extmem(full_id);
				if(rc) return -3;
			}

			// smaze i-tý prvek z RAM
			DevList::_list->erase(DevList::_list->begin() + i);

			return 0;

		// tohle zarizeni neni to, co hledam
		} else {
			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::info("aktualne mam %s, ale hledam %s\n", DevList::_list->at(i).full_id, full_id);
			#endif
		}
	}

	// zarizeni neexistovalo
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
 * @brief	Length of devlist saved in RAM
 * @param	none
 * @retval	length of devlist
 */
uint32_t DevList::list_length(){

	return DevList::_list->size();
}

/**
 * @brief	Docasna funkce pro kontrolu
 * @param	none
 * @retval	length of devlist
 */
uint32_t DevList::list_length_flash(){

	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	return DevList::_extmem_device_counter;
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
char DevList::save_to_extmem(device_item_struct *dev){

	// nacte z extmem counter zarizeni
	// zarizeni jsou uz nactene z konstruktoru, ale pro jistotu ;)
	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	#if DEVLIST_DEBUG_ENABLE

	ByzanceLogger::info("Chci do extmem pridat toto:\n");
	ByzanceLogger::info("%s, itf = %d, state = %d\n", dev->full_id, dev->itf, dev->state);

	device_item_struct read_dev;

	ByzanceLogger::info("devlist: budeme ukladat do extmem, kde je pred operaci %d zarizeni\n", DevList::_extmem_device_counter);
	for(uint32_t i = 0; i<DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &read_dev, sizeof(device_item_struct));
		ByzanceLogger::info("%03d - %s, itf = %d, state = %d\n", i, read_dev.full_id, read_dev.itf, read_dev.state);
	}
	#endif

	//todo: mohl by zkontrolovat extmem, jestli tam zarizeni nahodou neni
	// pokud by tam nebylo, tak by se nenacetlo v konstruktoru, ale stejne

	device_item_struct tmp_dev;

	memcpy(&tmp_dev, dev, sizeof(device_item_struct));

	tmp_dev.itf 			= ITF_UNKNOWN;
	tmp_dev.short_id 		= -1;
	tmp_dev.saved			= 1;
	tmp_dev.state			= STATE_UNKNOWN;
	tmp_dev.timeout_cnt 	= 0;

	// alokuje do extmem novou polozku devlistu
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + DevList::_extmem_device_counter*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist: device %s saved to extmem\n", dev->full_id);
	#endif

	// zvetsi velikost devlistu
	DevList::_extmem_device_counter++;

	// ulozi novou velikost devlistu
	DevList::_extmem->write_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist:po operaci je v extmem techto %d zarizeni\n", DevList::_extmem_device_counter);
	for(uint32_t i = 0; i < DevList::_extmem_device_counter; i++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + i*sizeof(device_item_struct), &read_dev, sizeof(device_item_struct));
		ByzanceLogger::info("%03d - %s, itf = %d, state = %d\n", i, read_dev.full_id, read_dev.itf, read_dev.state);
	}
	#endif

	return DEVLIST_ERROR;
}

// protected funkce, kterou si devlist volá sám uvnitř
// parametrem je struktura zařízení, co se má uložit do extmem
// return 0==Ok
// return !=0 neni ok

char DevList::remove_from_extmem(const char *full_id){

	device_item_struct tmp_dev;

	DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, &DevList::_extmem_device_counter, EXTMEM_SIZEOF_DEVLIST_COUNTER);

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist: budu mazat z extmem zarizeni s Full ID %s\n", full_id);

	ByzanceLogger::info("devlist: ve flashce jsou pred smazanim nasledujici %d zarizeni\n", DevList::_extmem_device_counter);
	for(uint32_t k = 0; k<DevList::_extmem_device_counter; k++){
		DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + k*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
		ByzanceLogger::info("Index = %03d, short id=0x%04X: %s\n", k, get_short_id(tmp_dev.full_id), tmp_dev.full_id);
	}
	#endif

	// nacte ulozene zarizeni z extmem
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
				#if DEVLIST_DEBUG_ENABLE
				ByzanceLogger::info("devlist: extmem posunuta z %d do %d\n", j+1, j);
				#endif

				j++;
			}

			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::info("devlist: ve flashce jsou po smazani nasledujici %d zarizeni\n", DevList::_extmem_device_counter);
			for(uint32_t k = 0; k<DevList::_extmem_device_counter; k++){
				DevList::_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_PLACE + k*sizeof(device_item_struct), &tmp_dev, sizeof(device_item_struct));
				ByzanceLogger::info("%03d - %s\n", k, tmp_dev.full_id);
			}
			#endif

			return 0;
		} else {
			#if DEVLIST_DEBUG_ENABLE
			ByzanceLogger::info("devlist: (%d) %s!=%s \n", i, tmp_dev.full_id, full_id);
			#endif
		}
	}

	#if DEVLIST_DEBUG_ENABLE
	ByzanceLogger::info("devlist: ve flashce se prvek %s nenasel \n", full_id);
	#endif

	return 0;
}


void DevList::print(void){

#if DEVLIST_DEBUG_ENABLE
	ItfEnum_TypeDef temp_it;
	StateEnum_TypeDef temp_state;
	char string_state[25];

	ByzanceLogger::log("Device list length = %d\n", DevList::list_length());

	for(uint8_t i = 0; i < DevList::list_length(); i++){
		temp_it = DevList::get_itf(DevList::get_full_id_at_index(i)) ;
		temp_state = DevList::get_state(i);
		switch (temp_state) {
			case STATE_UNKNOWN:
				strcpy(string_state, "UNKNOWN");
				break;
			case STATE_DISCONNECTED:
				strcpy(string_state, "DISCONNECTED");
				break;
			case STATE_ALIVE:
				strcpy(string_state, "ALIVE");
				break;
			case STATE_ENUMERATED:
				strcpy(string_state, "ENUMERATED");
				break;
			case STATE_TIMEOUT:
				strcpy(string_state, "TIMEOUT");
				break;
			case STATE_DEAD:
				strcpy(string_state, "DEAD");
				break;
			case STATE_ERROR:
				strcpy(string_state, "ERROR");
				break;
			default:
				break;
		}

		ByzanceLogger::log("[%2d] 0x%04X %s %-9s  saved=%d %-12s (0x%02X)\n",
				i,
				DevList::get_short_id(DevList::get_full_id_at_index(i)),
				DevList::get_full_id_at_index(i),
				temp_it == ITF_RS485 ? "ITF_RS485" : ( temp_it == ITF_NRF ? "ITF_NRF" : "ITF_ERR"),
				DevList::is_saved(i),
				string_state,
				temp_state);
	}
#endif
}


#endif /* defined(TARGET_BYZANCE_YODAG2) */
