/*
 * DeviceList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor
 */
#include "mbed.h"
#include "ProtocolDefinitions.h"

#ifndef BYZANCE_DEVICELIST_H_
#define BYZANCE_DEVICELIST_H_

#define DEV_LIST_CAPACITY			((uint16_t)16)	// Max. pocet pripojitelnych zarizeni
#define FULL_ID_LENGTH				((uint8_t)24)	// Delka stringu s Full ID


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

	public:

		/*
	 	 * konstruktor a destruktor
	 	 * asi by se mely prehodit jako private
	 	 * a vubec by se nemusely pouzivat
	 	 * metody by mely byt staticke
	 	 *
	 	 * alternativne to vymyslet,
	 	 * pokud pro kazdy interface bude vlastni list zarizeni
	 	 * to by pak davalo smysl delat instance listu,
	 	 * nebo pridat parametr pro interface
	 	*/
		DeviceList();
		//~DeviceList();

		int32_t create_new_short_id(void);

		// prida zarizeni do listu
		uint8_t add_new_device(uint8_t * pcFullID, uint16_t usShortID = 0, DeviceStatusEnumTypeDef eStatus = EXTDEV_STATUS_DEFAULT);

		// odebere zarizeni z listu
		uint8_t remove_device(uint8_t * pcFullID);

		// zjisti, jestli je zarizeni v listu
		int16_t is_dev_in_list(uint16_t usShortID);
		int16_t is_dev_in_list(uint8_t * pcFullID);

		// zjistí velikost listu
		uint32_t list_length(void);

		// zjistí dlouhou adresu zarizeni na konkretni pozici
		uint8_t* device_on_pos(uint32_t pos);


		void print_dev_list(void);

	protected:
		uint16_t	usDevCnt;		// Pocet obsazenych pozic v listu.
		uint16_t	usShortIdCntr;	// Promenna pomocna pri pridelovani short ID
		int32_t 	lTempShortId;

		DeviceItemStructTypeDef psList[DEV_LIST_CAPACITY];
};

#endif /* BYZANCE_DEVICELIST_H_ */
