/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor
 */
#include "DeviceList.h"
#ifdef DEVLISTSDBG
	extern Serial BusDbg;
#endif

DeviceList::DeviceList(void){
	usDevCnt = 0;
	usShortIdCntr = 0;
}

/**
 * Vygeneruju nove short ID.
 * Funkce vybere, ktere ID lze bezpecne pouzit (16b unsigned int)
 */
int32_t DeviceList::create_new_short_id(void){
	uint16_t	usTestShortId;

	usTestShortId = DeviceList::usShortIdCntr;
	for(uint16_t i = 0; i < 24; i++){
		if(DeviceList::is_dev_in_list(SHORT_ID_BASE_ADD + usTestShortId + i) == -1){
			return SHORT_ID_BASE_ADD + usTestShortId + i;
		}
	}
	return -1;
}


/**
 * Pridana nove zarizeni do device listu. Povinny parametr je full ID.
 * Volitelne lze preat short ID a device status.
 * Pri uspesnem pridani funkce vraci 0.
 */
uint8_t DeviceList::add_new_device(uint8_t * pcFullID, uint16_t usShortID, DeviceStatusEnumTypeDef eStatus){
	BUSDBG_DL("[AddNewDev] Full ID %s, short ID %d, %d\n\r", pcFullID, usShortID, (uint32_t) eStatus);

	if(usDevCnt < DEV_LIST_CAPACITY){
		if(pcFullID == NULL){ 	// Osetrim vstup
			return 2;
		}

		/*if(is_dev_in_list(pcFullID) == -1){ // Osetrim vstup - kontrola, jestli uz neni v listu
			BUSDBG_DL("[AddNewDev] Device nepridan, Full ID %s uz v listu je.\n\r", pcFullID);
			return 3;
		}*/

		// Prekopiruji Full ID
		strncpy((char *)psList[usDevCnt].pcFullID, (char *)pcFullID, FULL_ID_LENGTH);
		psList[usDevCnt].pcFullID[FULL_ID_LENGTH] = '\0';		// Pridam ukoncovaci znak.

		// Resim Short ID: kdyz takove short ID v listu neni, pouziji ho.
		if((is_dev_in_list(usShortID) == -1) && (usShortID != 0)){
			psList[usDevCnt].usShortID = usShortID;		// Ulozeni short ID
		}else{
			lTempShortId = create_new_short_id();
			if(lTempShortId == -1){
				return 2;
			}
			psList[usDevCnt].usShortID = lTempShortId;
		}

		// Ulozeni statusu
		psList[usDevCnt].eStatus = eStatus;
		BUSDBG_DL("[AddNewDev] Device pridan na index #%d s ID=%d\n\r", usDevCnt, psList[usDevCnt].usShortID);

		// Inkrementuju pocitadlo zaplneni
		usDevCnt++;
		return 0;
	}else{
		BUSDBG_DL("[AddNewDev] Device nepridan, list byl obsazeny.\n\r");
		return 1;
	}
}

/**
* Hledana zarizeni v seznamu podle short ID.
* Vraci index v poli. Kdyz zarizeni nenalezeno, vraci -1.
*/
int16_t DeviceList::is_dev_in_list(uint16_t usShortID){
	for (uint16_t i = 0; i < DEV_LIST_CAPACITY; i++) {
		if (psList[i].usShortID == usShortID){
			return i;
		}
	}
	return -1;
}

/**
* Hledana zarizeni v seznamu podle FULL ID.
* Vraci index v poli. Kdyz zarizeni nenalezeno, vraci -1.
* Vrací -2 kdyz predan NULL pointer.
*/
int16_t DeviceList::is_dev_in_list(uint8_t * pcFullID){
	if(pcFullID == NULL){ 	// Osetrim vstup
		return -2;
	}
	for (uint16_t i = 0; i < DEV_LIST_CAPACITY; i++) {
		if (strncmp((const char*)(psList[i].pcFullID), (const char*)pcFullID, FULL_ID_LENGTH) == 0){
			return i;
		}
	}
	return -1;
}


uint32_t list_length(void){
	// not implemented yet :)
	return 0;
}

	/**
	 * Do debug linky vyiskne cely device list (i neobsazene pozice).
	 */
	void DeviceList::print_dev_list(void){

#ifdef DEVLISTSDBG
		BUSDBG_DL("Device list (full %d/%d):\n\r[##] full ID, short ID, status\n\r", usDevCnt, DEV_LIST_CAPACITY);
		for(uint16_t i = 0; i < DEV_LIST_CAPACITY; i++){
			BUSDBG_DL("[%2d] 0x%24s   %05d   %3d\n\r", i, psList[i].pcFullID, psList[i].usShortID, (uint16_t)psList[i].eStatus);
		}
#endif
	}

