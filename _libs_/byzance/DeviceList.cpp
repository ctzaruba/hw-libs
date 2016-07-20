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
#ifdef DEVLISTSDBG
	BusDbg.printf("[AddNewDev] Full ID %s, short ID %d, %d\n\r", pcFullID, usShortID, (uint32_t) eStatus);
#endif

	if(usDevCnt < DEV_LIST_CAPACITY){
		if(pcFullID == NULL){ 	// Osetrim vstup
			return 2;
		}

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

#ifdef DEVLISTSDBG
		BusDbg.printf("[AddNewDev] Device pridan na pozici %d s ID=%d\n\r", usDevCnt, psList[usDevCnt].usShortID);
#endif

		// Inkrementuju pocitadlo zaplneni
		usDevCnt++;
		return 0;
	}else{
#ifdef DEVLISTSDBG
		BusDbg.printf("[AddNewDev] Device nepridan, list byl obsazeny.\n\r");
#endif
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

uint32_t list_length(void){
	// not implemented yet :)
	return 0;
}

	/**
	 * Do debug linky vyiskne cely device list (i neobsazene pozice).
	 */
	void DeviceList::print_dev_list(void){

#ifdef DEVLISTSDBG
		char pcTxt[100];
#ifdef DEVLISTSDBG
		BusDbg.printf("Device list (full %d/%d):\n\r[##] full ID, short ID, status\n\r", usDevCnt, DEV_LIST_CAPACITY);
#endif
		for(uint16_t i = 0; i < DEV_LIST_CAPACITY; i++){
			sprintf(pcTxt, "[%2d] 0x%24s   %05d   %3d\n\r", i, psList[i].pcFullID, psList[i].usShortID, (uint16_t)psList[i].eStatus);
			BusDbg.printf(pcTxt);
		}
#endif
	}

