/*
 * CommunicationInterface.h
 *
 *  Created on: 28. 6. 2016
 *      Author: Viktor
 */

#ifndef COMMUNICATIONINTERFACE_H_
#define COMMUNICATIONINTERFACE_H_

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#include "SerialPckt.h"
	#include "SerialProtocol.h"
	#include "WirelessPckt.h"
	#include "WirelessProtocol.h"
	#include "Protocol.h"
	#include "extmem.h"
#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#include "SerialPckt.h"
	#include "SerialProtocol.h"
	#include "Protocol.h"
#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	#include "WirelessPckt.h"
	#include "WirelessProtocol.h"
	#include "Protocol.h"
#else
	#error "Unknown target."
#endif



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	extern SerialProtocol Bus1;
	extern SerialProtocol Bus2;
	extern WirelessProtocol	Wrls;

	void UartBus1_CallbackRxFinished(void);
	void UartBus1_CallbackTxFinished(void);
	void UartBus1_CallbackRxLongData(void);
	void UartBus1_CallbackRxLongPart(void);
	void UartBus1_CallbackOverFlow(void);

	void UartBus2_CallbackRxFinished(void);
	void UartBus2_CallbackTxFinished(void);
	void UartBus2_CallbackRxLongData(void);
	void UartBus2_CallbackRxLongPart(void);
	void UartBus2_CallbackOverFlow(void);

	void UartWrls_CallbackRxFinished(void);
	void UartWrls_CallbackTxFinished(void);
	void UartWrls_CallbackRxLongData(void);
	void UartWrls_CallbackRxLongPart(void);
	void UartWrls_CallbackOverFlow(void);

#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	extern SerialProtocol Bus1;
	void UartBus1_CallbackRxFinished(void);
	void UartBus1_CallbackTxFinished(void);
	void UartBus1_CallbackRxLongData(void);
	void UartBus1_CallbackRxLongPart(void);
	void UartBus1_CallbackOverFlow(void);

#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	extern WirelessProtocol	Wrls;

	void UartWrls_CallbackRxFinished(void);
	void UartWrls_CallbackTxFinished(void);
	void UartWrls_CallbackRxLongData(void);
	void UartWrls_CallbackRxLongPart(void);
	void UartWrls_CallbackOverFlow(void);
#else
	#error "Unknown target."
#endif




void InitCommunication(void);
void CommunicationStateMachine(void const *args);



typedef struct BinUpdStruct{
    uint8_t        pucRxData;
    uint32_t    ulRxDataSize;    // Aktualni delka dat
    uint8_t        ucRxFlag;        // Aplikace nastavuje sama do 1, uzivatel po vyzvednuti dat nastavi 0.
}BinUpdTypeDef;

















#include "mbed.h"
#include "rtos.h"
#include "ProtocolTimeout.h"
#include "CommunicationInterface.h"
#include "DeviceList.h"

Thread 				*CommThread;	// Vlakno pro state machine cele komunikace.



#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	#pragma message("TARGET_BYZANCE_YODAG2")

	external_spiflash 	spi_settings;
	ExtMem 				*extmem;

	SerialProtocol 		Bus1(Y05, Y04, 115200, Y03);	// Y3 = dir yoda + exp. board
	DigitalIn			bus_de(Y02);					// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z

	SerialProtocol 		Bus2(X11, X09, 115200, X01);	// cokoli na liste
	//FIXME odkomentovat WirelessProtocol	Wrls(Y17, Y14, Y16, Y15, Y11, Y19, Y08, Y10, Y12, Y18);	// YODA

	DeviceList			sDevList;

#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	#pragma message("TARGET_BYZANCE_BUSKITG2")
	SerialProtocol 		Bus1(PA_2, PA_3, 115200, PA_1);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
	DigitalIn			bus_de(PB_7);					// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z


#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	#pragma message("TARGET_BYZANCE_WRLSKITG2")
	WirelessProtocol	Wrls(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC); // WRLSKIT
#else
	#error "Unknown target."
#endif




#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
void InitExtFlash(void){
	spi_settings.speed	 		= 84000000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	//PC_3, PC_2, PB_10, PD_7
	spi_settings.spi_mosi		= PC_3;
	spi_settings.spi_miso		= PC_2;
	spi_settings.spi_sck		= PB_10;
	spi_settings.spi_csn		= PD_7;

	extmem = new ExtMem(spi_settings);
}
#endif







/**
 * Nastaveni callbacku (volitelne vsechny nebo jen cast, napr Rx. callback) a
 * spusteni vlakna starajiciho se o komunikaci.
 */
void InitCommunication(void){
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	Bus1.AttachRxFinished(&UartBus1_CallbackRxFinished);
	Bus1.AttachTxFinished(&UartBus1_CallbackTxFinished);
	Bus1.AttachRxLongData(&UartBus1_CallbackRxLongData);
	Bus1.AttachRxLongPart(&UartBus1_CallbackRxLongPart);
	Bus1.AttachOverFlow(&UartBus1_CallbackOverFlow);
	Bus1.AttachDevList(&sDevList);

	Bus2.AttachRxFinished(&UartBus2_CallbackRxFinished);
	Bus2.AttachTxFinished(&UartBus2_CallbackTxFinished);
	Bus2.AttachRxLongData(&UartBus2_CallbackRxLongData);
	Bus2.AttachRxLongPart(&UartBus2_CallbackRxLongPart);
	Bus2.AttachOverFlow(&UartBus2_CallbackOverFlow);
	Bus2.AttachDevList(&sDevList);

	//FIXME odkomentovat
	/*
	Wrls.AttachRxFinished(&UartWrls_CallbackRxFinished);
	Wrls.AttachTxFinished(&UartWrls_CallbackTxFinished);
	Wrls.AttachRxLongData(&UartWrls_CallbackRxLongData);
	Wrls.AttachRxLongPart(&UartWrls_CallbackRxLongPart);
	Wrls.AttachOverFlow(&UartWrls_CallbackOverFlow);
	Wrls.AttachDevList(&sDevList);*/



#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	Bus1.AttachRxFinished(&UartBus1_CallbackRxFinished);
	Bus1.AttachTxFinished(&UartBus1_CallbackTxFinished);
	Bus1.AttachRxLongData(&UartBus1_CallbackRxLongData);
	Bus1.AttachRxLongPart(&UartBus1_CallbackRxLongPart);
	Bus1.AttachOverFlow(&UartBus1_CallbackOverFlow);

#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	Wrls.AttachRxFinished(&UartWrls_CallbackRxFinished);
	Wrls.AttachTxFinished(&UartWrls_CallbackTxFinished);
	Wrls.AttachRxLongData(&UartWrls_CallbackRxLongData);
	Wrls.AttachRxLongPart(&UartWrls_CallbackRxLongPart);
	Wrls.AttachOverFlow(&UartWrls_CallbackOverFlow);
#else
	#error "Unknown target."
#endif


	CommThread = new Thread(CommunicationStateMachine);
	CommThread->set_priority(osPriorityAboveNormal);
}








template<class T>
void ReflashDevice(T * pT){

    for(uint32_t i = 0; i < pT->template ulRxDataSize; i++){
        BusDbg.printf((const char*)"%c,", pT->template pucRxData[i]);
    }

}



void ReflashErase(void){
    FLASH_EraseInitTypeDef EraseInitStruct;

 /*   // Vymazani stranek flashky
    EraseInitStruct.TypeErase = FLASH_TYPEERASE_SECTORS;    // Chci mazat po sektorech
    EraseInitStruct.PageAddress = APPLICATION_ADDRESS;        // Zacinam mazat
    EraseInitStruct.NbPages = ERASE_SECTORS_CNT;    // Mazat budu tolik sektoru


    if (HAL_FLASHEx_Erase(&EraseInitStruct, &SectorError) != HAL_OK) {
        SerialBoot_SendString(BOOT_MSG_FLASH_ERASE_FAIL);
        return (unsigned char)SectorError;
    }*/
}






#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	void UartBus1_CallbackRxFinished(void){
		BusDbg.printf((const char*)"***** BUS1 Rx Finished Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");

		BusDbg.printf((const char*)"%\n\rNyni reflash:\n\r");

		Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.

		//ReflashDevice(Bus2.psItf);
	}

	void UartBus1_CallbackTxFinished(void){
		BusDbg.printf((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartBus1_CallbackRxLongData(void){
		BusDbg.printf((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
	}
	void UartBus1_CallbackRxLongPart(void){
		BusDbg.printf((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartBus1_CallbackOverFlow(void){
		BusDbg.printf((const char*)"***** BUS1 OverFlow Callback.\n\r");
	}




	void UartBus2_CallbackRxFinished(void){
		BusDbg.printf((const char*)"***** BUS2 Rx Finished Callback = %03dB.\n\r", Bus2.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Bus2.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Bus2.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Bus2.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartBus2_CallbackTxFinished(void){
		BusDbg.printf((const char*)"***** BUS2 Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartBus2_CallbackRxLongData(void){
		BusDbg.printf((const char*)"***** BUS2 Rx Long Data Detected Callback.\n\r");
	}
	void UartBus2_CallbackRxLongPart(void){
		BusDbg.printf((const char*)"***** BUS2 Rx Long - data available Callback = %03dB.\n\r", Bus2.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Bus2.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Bus2.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Bus2.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartBus2_CallbackOverFlow(void){
		BusDbg.printf((const char*)"***** BUS2 OverFlow Callback.\n\r");
	}




	//FIXME odkomentovat
	/*
	void UartWrls_CallbackRxFinished(void){
		BusDbg.printf((const char*)"***** WRLS Rx Finished Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackTxFinished(void){
		BusDbg.printf((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartWrls_CallbackRxLongData(void){
		BusDbg.printf((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
	}
	void UartWrls_CallbackRxLongPart(void){
		BusDbg.printf((const char*)"***** WRLS Rx Long - data available Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackOverFlow(void){
		BusDbg.printf((const char*)"***** WRLS OverFlow Callback.\n\r");
	}
*/

#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
	void UartBus1_CallbackRxFinished(void){
		BusDbg.printf((const char*)"***** BUS1 Rx Finished Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");

		BusDbg.printf((const char*)"%\n\rNyni reflash:\n\r");

		Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.

		//ReflashDevice(Bus2.psItf);
	}

	void UartBus1_CallbackTxFinished(void){
		BusDbg.printf((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartBus1_CallbackRxLongData(void){
		BusDbg.printf((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
	}
	void UartBus1_CallbackRxLongPart(void){
		BusDbg.printf((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Bus1.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Bus1.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Bus1.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Bus1.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartBus1_CallbackOverFlow(void){
		BusDbg.printf((const char*)"***** BUS1 OverFlow Callback.\n\r");
	}

#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
	void UartWrls_CallbackRxFinished(void){
		BusDbg.printf((const char*)"***** WRLS Rx Finished Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackTxFinished(void){
		BusDbg.printf((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartWrls_CallbackRxLongData(void){
		BusDbg.printf((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
	}
	void UartWrls_CallbackRxLongPart(void){
		BusDbg.printf((const char*)"***** WRLS Rx Long - data available Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BusDbg.printf((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BusDbg.printf((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackOverFlow(void){
		BusDbg.printf((const char*)"***** WRLS OverFlow Callback.\n\r");
	}
#else
	#error "Unknown target."
#endif





/**
 * State machine cele komunikace.
 * Vlakno je volano podle volby cekaci doby Thread::wait(50);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void CommunicationStateMachine(void const *args){
	while(true){
		#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
			Bus1.StateMachine();
			Bus2.StateMachine();
			//FIXME odkomentovat Wrls.StateMachine();
		#elif defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)
			Bus1.StateMachine();
		#elif defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER)
			Wrls.StateMachine();
		#else
			#error "Unknown target."
		#endif

		Thread::wait(50);
	}
}
























#endif /* COMMUNICATIONINTERFACE_H_ */
