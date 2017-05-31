/*
 * DevList.h
 *
 *  Created on: 11. 7. 2016
 *      Author: Viktor, Martin
 */
#ifndef BYZANCE_DEVLIST_STRUCTS_H_
#define BYZANCE_DEVLIST_STRUCTS_H_

#include "mbed.h"
#include "Countdown.h"


#define DEV_LIST_CAPACITY			((uint16_t)32)	// Max. pocet pripojitelnych zarizeni
#define FULL_ID_LENGTH				((uint8_t)24)	// Delka stringu s Full ID

// v případě změny aktualizovat na wiki jako návratovou hodnotu device->get v commands
typedef enum : unsigned char {
	ITF_UNKNOWN = 0x00,
	ITF_NRF		= 0x01,
	ITF_RS485 	= 0x02,
	ITF_LOWPAN	= 0x03,
	ITF_ERROR	= 0xFF
} ItfEnum_TypeDef;     

// v případě změny aktualizovat na wiki jako návratovou hodnotu device->get v commands
typedef enum : unsigned char {
	DEV_STATE_UNKNOWN		= 0x00, // Device zatim nema nastaveny zadny stav, tj po startu.
	DEV_STATE_DISCONNECTED	= 0x01, // Device je odpojeno - Homer si s nim nechce povidat.
	DEV_STATE_ADD			= 0x02, // Device se bude enumerovat (prechodny stav), Yoda poslal prikaz add.
	DEV_STATE_ALIVE  		= 0x03, // Enumerace probiha (prechodny stav).
	DEV_STATE_ENUMERATED	= 0x04,	// Je enumerovano a normalne zije a komunikuje.
	DEV_STATE_REMOVE		= 0x05,	// Device se ma zakazat (prechodny stav), Yoda poslal prikaz remove.
	DEV_STATE_TIMEOUT		= 0x14, // Nekolikrat neodpovedelo, ale jeste neni prohlaseno za mrtve.
	DEV_STATE_DEAD			= 0x15, // Prohlaseno za mrtve - neodpovida.
	DEV_STATE_LOST			= 0x16,	// Device prestal slyset ping zpravy.
	DEV_STATE_ERROR			= 0x20	// error
} StateEnum_TypeDef;   

// ifdef musi byt az tu, protoze device potrebuji definice itf a state
#if defined(TARGET_BYZANCE_YODAG2)

typedef enum : unsigned char {
	DEVLIST_OK				= 0x00, // vše ok
	DEVLIST_REINIT			= 0x01, // snažím se inicializovat už inicializovaný devlist
	DEVLIST_NOT_INIT		= 0x02, // list nebyl inicializovaný a něco po něm chcu
	DEVLIST_FULL			= 0x03, // devlist je plný
	DEVLIST_EMPTY  			= 0x04, // devlist je prázdný
	DEVLIST_OVERFLOW		= 0x05, // devlist overflow - může nastat v případě chyby externí paměti
	DEVLIST_SHORT_ID_GEN	= 0x06, // chyba pri generovani short id
	DEVLIST_INVALID_INPUT	= 0x07, // nevalidni vstupni parametr funkce
	DEVLIST_INVALID_DEVICE  = 0x08, // Device s danym Full/Short ID neexistuje
	DEVLIST_BUSY			= 0x09, // devlist vyuziva jine vlakno a nepodarilo se ho odemknout v ziskanem case
	DEVLIST_EXTMEM			= 0x0A, // devlist vyuziva jine vlakno a nepodarilo se ho odemknout v ziskanem case
	DEVLIST_ERROR			= 0xFF
} DevList_TypeDef;

class ExtMem;     

struct device_item_struct {
   char					full_id[FULL_ID_LENGTH + 1];	// ASCII full id
   int16_t 				short_id;						// Device Short ID
   ItfEnum_TypeDef		itf;							// interface
   unsigned char		saved;							// if its saved in
   StateEnum_TypeDef	state;							// state of the device
   unsigned char		timeout_cnt;					// timeout counter
   unsigned char		activity_cntr;                  // Pomocna promenna pro pro beh device manageru
   int32_t				time;							// Pomocna promenna pro pro casovani device manageru
   Countdown			cntdwn;

   char					alias[32];					// Na to sere pes...
};

#endif

#endif /* BYZANCE_DEVLIST_STRUCTS_H_ */
