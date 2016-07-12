/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor
 */

#ifndef BYZANCE_DEVICELIST_H_
#define BYZANCE_DEVICELIST_H_

#define DEV_LIST_CAPACITY			((uint16_t)16)	// Max. pocet pripojitelnych zarizeni
#define FULL_ID_LENGTH				((uint8_t)24)	// Delka stringu s Full ID
#define	SHORT_ID_BASE				((uint16_t)0xAA00)


typedef enum {
	EXTDEV_STATUS_AVAILABLE	= 0b00000001,	// zařízení je přítomno na sběrnici
	EXTDEV_STATUS_KNOWN		= 0b00000010,	// zařízení mám uloženo v paměti (např. na kartě) a znám ho
	EXTDEV_STATUS_WORKING	= 0b00000100,	// pokud je zařízení přítomno na sběrnici a zároveň ho mám uložené, prohlásím ho za funkční
	EXTDEV_STATUS_TIMEOUT	= 0b00001000,	// zařízení neodpovědělo při posledním dotazu
	EXTDEV_STATUS_DEAD		= 0b00010000,	// zařízení jsem prohlásil za mrtvé/odpojené a dál se s ním nebudu bavit
	EXTDEV_STATUS_DEFAULT   = 0b00100000
} DeviceStatusEnumTypeDef;



// Struktura pro vymenu ID zarizei
typedef struct DeviceItemStruct{
	uint8_t					pcFullID[FULL_ID_LENGTH + 1];	// Full ID je FULL_ID_LENGTH znaku (stringem hexadec. zapsano 96b dlouho cele cislo).
	uint16_t				usShortID;		// Zarizeni pridelene ID (jedinecne v ramci jednoho spusteni site).
	DeviceStatusEnumTypeDef eStatus;
}DeviceItemStructTypeDef;




class DeviceList{
protected:
	uint16_t	usDevCnt;		// Pocet obsazenych pozic v listu.
	uint16_t	usShortIdCntr;	// Promenna pomocna pri pridelovani short ID
	int32_t 	lTempShortId;

public:
	DeviceItemStructTypeDef psList[DEV_LIST_CAPACITY];


	DeviceList(){
		usDevCnt = 0;
	};



	/**
	 * Vygeneruju nove short ID.
	 * Funkce vybere, ktere ID lze bezpecne pouzit (16b unsigned int)
	 */
	int32_t create_new_short_id(void){
		uint16_t	usTestShortId;

		usTestShortId = usShortIdCntr;
		for(uint16_t i = 0; i < 24; i++){
			if(is_dev_in_list(SHORT_ID_BASE + usTestShortId + i) == -1){
				return SHORT_ID_BASE + usTestShortId + i;
			}
		}
		return -1;
	}


	/**
	 * Pridana nove zarizeni do device listu. Povinny parametr je full ID.
	 * Volitelne lze preat short ID a device status.
	 * Pri uspesnem pridani funkce vraci 0.
	 */
	uint8_t add_new_device(uint8_t * pcFullID, uint16_t usShortID = 0, DeviceStatusEnumTypeDef eStatus = EXTDEV_STATUS_DEFAULT){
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

			// Resim Short ID: kdyz takove short ID v listu neni, pouziji ho (nulu jako ID neberu)
			if((is_dev_in_list(usShortID) == -1) && (usShortID != 0)){
				psList[usDevCnt].usShortID = usShortID;		// Ulozeni short ID
			}else{
				if(lTempShortId == -1){
					return 2;
				}
				psList[usDevCnt].usShortID = lTempShortId;
			}

			// Ulozeni statusu
			psList[usDevCnt].eStatus = eStatus;

			// Inkrementuju pocitadlo zaplneni
			usDevCnt++;

#ifdef DEVLISTSDBG
			BusDbg.printf("[AddNewDev] Device pridan s ID=%d\n\r", psList[usDevCnt - 1].usShortID);
#endif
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
	int16_t is_dev_in_list(uint16_t usShortID){
		for (uint16_t i = 0; i < DEV_LIST_CAPACITY; i++) {
			if (psList[i].usShortID == usShortID){
				return i;
			}
		}
		return -1;

	}


#ifdef DEVLISTSDBG
	/**
	 * Do debug linky vyiskne cely device list (i neobsazene pozice).
	 */
	void print_dev_list(void){
		char pcTxt[100];

		BusDbg.printf("Device list (full %d/%d):\n\r [##] full ID, short ID, status", usDevCnt, DEV_LIST_CAPACITY);
		for(uint16_t i = 0; i < DEV_LIST_CAPACITY; i++){
			sprintf(pcTxt, "[%2d] 0x%24s   %05d   %3d\n\r", i, psList[i].pcFullID, psList[i].usShortID, (uint16_t)psList[i].eStatus);
			BusDbg.printf(pcTxt);
		}
	}
#endif

};


#endif /* BYZANCE_DEVICELIST_H_ */
