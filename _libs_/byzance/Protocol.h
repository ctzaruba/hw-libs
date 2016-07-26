/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   Protocol.h
 * Author: Viktor
 *
 * Created on 24. června 2016, 11:32
 */

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#if defined(TARGET_BYZANCE_YODAG2)
#include "extmem.h"
#include "extmem_config.h"
#endif

extern void 		Dbg1(uint8_t i);
extern void 		Tgl1(void);
extern void 		Tgl2(void);
extern void 		Dbg2(uint8_t i);

extern Serial 		BusDbg;

#define 	PCKT_SIZE_ALL				(32)	// Fyzicka delka packetu na sbernici (v bytech)
#define		PCKT_SIZE_DATA				(24)	// Pocet datovych bytu v packetu.
#define		PCKT_ACK_LENGTH				(8)		// Celkova delka datove casti ACK packetu.

#define		DATA_RX_SIZE_BUFF			(300)	// Velikost bufferu na cista (!) prichozi data. Sude cislo!
#define		PCKT_ACK_EVERY				(1)		// Po kolika datovych packetech se posle ACK
#define		PCKT_BUFF_DEPTH				(PCKT_ACK_EVERY)		// Pocet bufferu pro Rx data packetu

#define		BIN_BLOCK_CONST				(3*3)
#define		BIN_BLOCK_SIZE				(BIN_BLOCK_CONST * PCKT_ACK_EVERY * PCKT_SIZE_DATA)	// Velikost bloku binarky, ktera se najednou nacte
																// MCU na wrlskit 2g STM32F030CC, tzn. page size = 2kB, 32kB RAM, 256kB FLASH

#define		TIMEOUT_RX_CLEAR_BUFF		(2500)	// [ms] - cas k vymazani rx bufferu
#define		TIMEOUT_TX_REPEAT_DELAY		(2000)	// [ms] - cas, po kterem jsou poprve zopakovana data (= cas na prijmuti ACK packetu)
#define		TIMEOUT_TX_REPEAT_PERIOD	(500)	// [ms] - cas mezi znovu vyslanim opakovanych dat
#define 	TIMEOUT_ATTEMPT_CNT			(6)	// Kolikrat se pokusim zopakovat zpravu nez se na to vykaslu (!!! min. 2 !!!)

#if DATA_RX_SIZE_BUFF/2 < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#pragma message ( "Unsafe PCKT_ACK_EVERY count (too high value)." )
#endif

#if DATA_RX_SIZE_BUFF < (PCKT_SIZE_DATA * PCKT_ACK_EVERY)
	#error Value PCKT_ACK_EVERY too high (higher than DATA_RX_SIZE_BUFF)
#endif



// Struktura pro data vyuzivana v ramci jednoho packetu
typedef struct PcktStruct{
	volatile uint8_t *pucRxBuff;
	volatile uint8_t *pucRxBuffFull;	// Pracovni buffer (ISR do neho sype data) a vyzvedavaci buffer (State machine z neho bere data).
	volatile uint8_t pucRxBuffA[PCKT_SIZE_ALL + 2];
	volatile uint8_t pucRxBuffB[PCKT_SIZE_ALL + 2];	// Skutecne buffery pro Rx packetu
	uint8_t pucTxBuff[PCKT_SIZE_ALL + 2];
	uint8_t pucTxBinBuff[BIN_BLOCK_SIZE + 10];

	volatile uint8_t pucRxBuffAll_Comm[2][PCKT_BUFF_DEPTH][PCKT_SIZE_ALL + 2];
	volatile uint8_t pucRxBuffAll_Empty[2];
	volatile uint8_t pucRxBuffAll_Full[2];

	volatile uint16_t usAckEveryN;
	volatile uint16_t usRxAckEveryCntr;
	volatile uint16_t usTxAckEveryCntr;

	volatile uint8_t ucHwIsrEnable;
	volatile uint8_t ucRepeatTransfer;


	volatile uint8_t 	ucRxCntr;		// Pocitadlo prijatych znaku z packetu.
	volatile uint16_t 	uiRxIDLast;		// ID packetu.
	volatile uint8_t 	ucRxIsrFlag;	// Flag pro vyzvednuti noveho pcktu (1 = pckt pripraven k vyzvednuti).
	volatile uint8_t	ucWaitForAck;	// Info ridici prijimani ACK u instance, ktera prave odesla data.
	volatile uint16_t	uiTxID;
}PcktStructTypeDef;






// Struktura nadrazena packetum, zastresuje cela vysilana data
typedef struct DataStruct{

	uint16_t	uiTxPcktCntr;	// Kolik packetu z dat jsem uz odeslal.
	uint16_t	uiTxPcktCntAll;	// Celkovy pocet packetu v datech.
	uint16_t 	uiTxSubCntr;	// Pocitadlo pcktu pri odesilani s potvrzenim az po N.
	uint16_t 	uiTxAttemptCntr;// Pocitadlo pokusu o vyslani dat.


	int32_t		lLastValidAckNum;	// Cislo posledniho korektne prijateho ACK

    uint32_t 	ulTxDataLen;	// Celkova cistych delka odesilanych dat.
    uint8_t 	*pucTxData;		// Pointer na odesilana data (uziv. aplikace musi data drzet v pameti, nemuzu si tvorit jejich kopii u velkych dat).

    uint8_t		pucRxData[DATA_RX_SIZE_BUFF];	// Velikost prijimaciho bufferu na cista (!) data.
    uint32_t	ulRxDataCntr;	// Citac pro zaplneni prijimaciho bufferu pucRxData.

    uint8_t		*pucRxDataWork, *pucRxDataBackUp, *pucRxDataA, *pucRxDataB;	// Pomocne pointery na hlavni DATA RxBuffer.
    uint32_t	ulRxBuffSize;	// Aktualni delka hlavniho DATA RxBufferu (= celkova kapacita bufferu, ne obsazenost).

    // Pointery na function pointer callbacky.
 	// Volani interne uvnitr tridy:
	// 		RxFinished_function_pointer.call(8);
	// Registrace callbacku mimo tridu:
	//		instance->attach_RxFinished(this, &NazevTridy::JmenoFukce);
	FunctionPointerArg1<void, DataTypes> pfRxFinishedSystem_function_pointer;
	FunctionPointerArg1<void, DataTypes> pfTxFinishedSystem_function_pointer;
	FunctionPointerArg1<void, DataTypes> pfRxLongPartSystem_function_pointer;

	// Zbyle klasicke callbacky
	/*void 		(*pfCallbackRxFinished)(void);
    void 		(*pfCallbackTxFinished)(void);
    void 		(*pfCallbackRxLongData)(void);
    void 		(*pfCallbackRxLongPart)(void);
    void 		(*pfCallbackOverFlow)(void);*/

    // Promenne pro asynchronni zpracovani pozadavku na odesilani dat.
    uint8_t		ucCmdProc;
    uint8_t * 	pucCmdData;
    uint32_t 	ulCmdLength;
    DataTypes 	eCmdType;
    uint16_t 	usCmdShortIdTx;
    uint8_t		ucCmdBinActive;

    uint8_t		ucBinActive;			// Flag, jestli prenasim nebo neprenasim binarku.
    DataTypes 	eType;					// Typ dat
    uint32_t	ulBinOffset;
}DataStructTypeDef;



typedef struct ItfStruct{
	uint8_t		*pucRxData;
	uint32_t	ulRxDataSize;	// Aktualni delka dat
	uint8_t		ucRxFlag;		// Aplikace nastavuje sama do 1, uzivatel po vyzvednuti dat nastavi 0.
	uint8_t		ucIsConnected;	// Device je/neni sparovany s Yodou

	// User callbacky
	void 		(*pfCallbackRxFinished)(void);
    void 		(*pfCallbackTxFinished)(void);
    void 		(*pfCallbackRxLongData)(void);
    void 		(*pfCallbackRxLongPart)(void);
    void 		(*pfCallbackOverFlow)(void);
    void 		(*pfCallbackTxFailed)(void);

    uint8_t		ucPom;

    uint16_t 	*pusMyShortID;
    uint16_t 	usShortIdTx;
}ItfStructTypeDef;


// Struktura pro prenos binarky
typedef struct BinStruct{
	uint8_t 	pucBin[BIN_BLOCK_SIZE];	// Prostor pro cas binarky
	uint32_t	uiBinTotalSize;			// Celkova velikost binarky v B
	uint32_t	uiBlockCntr;			// Citac poctu prenesenych bloku
	uint32_t	uiBlockTotalCnt;		// Celkovy pocet bloku binarky
}BinStructTypeDef;





/**
 * Chip ID ma 96b, tj. 24 Bytu (MAC adresa je 48b a je to hexa string 12 Bytu).
 * U STM32F0 to zacina na adrese 0x1FFF F7AC.
 * https://techoverflow.net/blog/2015/02/03/reading-the-stm32-unique-device-id-in-c/
 *
 * Vstupem je pointer na char o delce min. 25 znaku.
 */
static void GetChipID(char * pcID){
	char pcPart[10];

	if (pcID == NULL){
		return;
	}

	sprintf(pcPart, "%08X", (int)STM32_UUID[0]);
	strcpy(pcID, pcPart);

	sprintf(pcPart, "%08X", (int)STM32_UUID[1]);
	strcat(pcID, pcPart);

	sprintf(pcPart, "%08X", (int)STM32_UUID[2]);
	strcat(pcID, pcPart);

	return;
}

static uint32_t GetChipSeed(void){
	return (uint32_t)(STM32_UUID[2] + STM32_UUID[1] + STM32_UUID[0]);
}



/**
 * Generuje pseudo nahodne 16b ID.
 */
static uint16_t GetRandomId(void){
	/*srand(time(NULL));	// Seed
	return (0x1234 + rand()/1024);*/
	return 0;
}


template <class T>
class Protocol {

// ################################################################################################
// ############
// ############ 	PROTECTED
// ############
// ################################################################################################
protected:
	T 					*_bus;
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	ExtMem 				*_extmem;
#endif




// ################################################################################################
// ############
// ############ 	PUBLIC
// ############
// ################################################################################################
public:
	ItfStructTypeDef	sItf;
	ProtocolTimeout 	*_tout;




	// Konstruktor tridy
	Protocol( T *bus, ProtocolTimeout *tout, uint16_t * pusMyShortI){
		_bus = bus;
		_tout = tout;

		sData.uiTxPcktCntr = 0;
		sData.ulRxDataCntr = 0;
		sData.uiTxSubCntr = 0;
		sData.pucRxDataBackUp = sData.pucRxDataWork;
		sData.pucRxDataWork = sData.pucRxData;		// Standartni buffer.
		sData.ulRxBuffSize = DATA_RX_SIZE_BUFF;
		sItf.pfCallbackTxFailed = NULL;
		sItf.pfCallbackOverFlow = NULL;
		sItf.pfCallbackRxFinished = NULL;
		sItf.pfCallbackRxLongData = NULL;
		sItf.pfCallbackRxLongPart = NULL;
		sItf.pfCallbackTxFinished = NULL;
		sItf.ucRxFlag = 0;
		sData.lLastValidAckNum = -1;	// Nutne zaporne (test if -1 < 0).

		_bus->template sPckt.ucRxIsrFlag = 0;
		_bus->template ucTxActive = 0;
		_bus->template sPckt.ucRxCntr = 0;
		_bus->template sPckt.ucWaitForAck = 0;
		_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;
		_bus->template sPckt.usRxAckEveryCntr = 0;
		_bus->template sPckt.usTxAckEveryCntr = 0;
		_bus->template ucBuffActive = 0;	// Zacinam na 0. bufferu
		_bus->template sPckt.pucRxBuff = _bus->template sPckt.pucRxBuffAll_Comm[0][0];	// Zacinam na 0. bufferu na 0. prvku
		_bus->template sPckt.pucRxBuffAll_Full[0] = 0;
		_bus->template sPckt.pucRxBuffAll_Full[1] = 0;
		_bus->template sPckt.pucRxBuffAll_Empty[0] = 1;
		_bus->template sPckt.pucRxBuffAll_Empty[1] = 1;
		_bus->template sPckt.ucRepeatTransfer = 0;

		sData.ucCmdProc = 0;
		sData.pucCmdData = NULL;
		sData.ulCmdLength = 0;
		sData.ulBinOffset = 0;

		sItf.pusMyShortID = pusMyShortI;


		sItf.ucIsConnected = 0;

		_tout->lLastAck = _tout->read_ms();
		_tout->lRxTout = _tout->lLastAck;
	}






	void inline StateMachine(void){
//#ifdef PRTCLDBG_XX_STATE_MACHINE
		//BusDbg.printf((const char*)"     Rx=%d, Tx=%d\n\r", _bus->template sPckt.ucRxIsrFlag, _bus->template ucTxActive);
//#endif
		//extern DigitalOut 		green;

		//green = 1;
		StateMachineRx();
		StateMachineTx();
		//green = 0;
	}


#ifdef PRTCLDBG_FW
	void CreateDummyDataLoc(uint8_t* pucData, uint16_t uiLen) {
		for (uint16_t j = 0; j < uiLen; j++)
			pucData[j] = (uint8_t) ('A') + (j % 26);
	}
#endif


	/**
	 * Zajisti odeslani binarky ulozene v externi FLASH pameti Yody do device.
	 * Staci zavolat a fce se o cele postara.
	 *
	 * @param Delka binarky v Bytech.
	 * @param Short ID device kam ma byt binarka dorucena.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t SendFw(uint32_t uiLength, uint16_t usShortID){

#ifdef PRTCLDBG_FW
		static uint8_t pcPole[2500];

		CreateDummyDataLoc(pcPole, 2500);
		BUSDBG("Dummy generated.\n\r");

		_extmem->write_data(EXTPART_DEVICE_FIRMWARE, 0, pcPole, 2500);
		wait_ms(500);
		BUSDBG("Dummy wrote %c, %c, %c, %c, %c.\n\r",pcPole[0], pcPole[1], pcPole[2], pcPole[3], pcPole[4]);
#endif

		// Nactu prvni blok binarky z externi flashky, dalsi bloky si sam nacita Tx statemachine protokolu.
		_extmem->read_data(EXTPART_DEVICE_FIRMWARE, 0, sBin.pucBin, BIN_BLOCK_SIZE);
		//BUSDBG("%Dummy read: %c, %c, %c, %c, %c.\n\r",sBin.pucBin[0], sBin.pucBin[1], sBin.pucBin[2], sBin.pucBin[3], sBin.pucBin[4]);

#ifdef PRTCLDBG_FW
		BusDbg.printf("Uvodni nacteni dat (%dB):\n\r", BIN_BLOCK_SIZE);
		for(uint32_t i = 0; i < BIN_BLOCK_SIZE; i++){
			BusDbg.printf("%c,", sBin.pucBin[i]);
		}
		BusDbg.printf("\n\r");
#endif


		sBin.uiBinTotalSize = uiLength;
		sBin.uiBlockCntr = 1;

		// Spocitam si, kolik bloku celkem budu z flashky vycitat (kolikrat udelam flash read)
		sBin.uiBlockTotalCnt = sBin.uiBinTotalSize/BIN_BLOCK_SIZE;
		if((sBin.uiBlockTotalCnt * BIN_BLOCK_SIZE) < sBin.uiBinTotalSize){
			sBin.uiBlockTotalCnt++; //Prictu jeden blok , ktery neni cely zaplneny.
		}

		// Predam prvni cast dat a celkovou (!) delku dat.
		SendData(sBin.pucBin, sBin.uiBinTotalSize, usShortID, TYPE_BINARY, 1);
		return 0;
	}
#endif

	/**
	 * Funkce pro odeslani dat, staci zavolat a ona se cela postara.
	 * Teno prikaz je zcela ignorovan, pokud neni dokoncena predchozi odesilaci udalost.
	 *
	 * @param pucDataLoc Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param uiLength Delka odesilanych dat.
	 * @param usTargetShortID Adresa, kam maji byt data dorucena.
	 */
	uint8_t SendData(uint8_t * pucData, uint32_t ulLength, uint16_t usTargetShortID, DataTypes eType = TYPE_USER_DATA, uint8_t ucBin = 0) {
		sData.pucCmdData = pucData;
		sData.ulCmdLength = ulLength;
		sData.usCmdShortIdTx = usTargetShortID;
		sData.eCmdType = eType;
		sData.ucCmdBinActive = ucBin;

		sData.ucCmdProc = 1;
		return 0;
	}


	// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	template<typename Tloc>
	void AttachRxFinished(Tloc *object, void (Tloc::*member)(DataTypes)) {
		sData.pfRxFinishedSystem_function_pointer.attach(object, member);
	}

	// Uzivatelsky callback volany po dokonceni prijmu celych dat (komplet data k vyzvednuti).
	void AttachRxFinished(void (*pfCb)(void)){
		sItf.pfCallbackRxFinished = pfCb;
	}



	// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	template<typename Tloc>
	void AttachTxFinished(Tloc *object, void (Tloc::*member)(DataTypes)) {
		sData.pfTxFinishedSystem_function_pointer.attach(object, member);
	}

	// Uzivatelsky callback volany po dokonceni odesilani celych dat (po prijeti posledniho ACK).
	void AttachTxFinished(void (*pfCb)(void)){
		sItf.pfCallbackTxFinished = pfCb;
	}


	// Uzivatelsky callback volany po prijeti prvniho packetu a zjisteni, ze se mi prijimana data nevejdou do Rxbuferu.
	// Tzn. ze si data bude muset uzivatel vyzvedavat postupne.
	void AttachRxLongData(void (*pfCb)(void)){
		sItf.pfCallbackRxLongData = pfCb;
	}



	// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
	template<typename Tloc>
	void AttachRxLongPart(Tloc *object, void (Tloc::*member)(DataTypes)) {
		sData.pfRxLongPartSystem_function_pointer.attach(object, member);
	}

	// Uzivatelsky callback volany po zaplneni dilciho bufferu pro multibuffer prijem v rezimu dlouhych dat
	void AttachRxLongPart(void (*pfCb)(void)){
		sItf.pfCallbackRxLongPart = pfCb;
	}




	// Uzivatelsky callback volany pri preteceni Rx bufferu (zavolani callbacku = ztrata dat).
	void AttachOverFlow(void (*pfCb)(void)){
		sItf.pfCallbackOverFlow = pfCb;
	}


	// Uzivatelsky callback volany pri preteceni Rx bufferu (zavolani callbacku = ztrata dat).
	void AttachTxFailed(void (*pfCb)(void)){
		sItf.pfCallbackTxFailed = pfCb;
	}




	void AttachMyShortId(uint16_t * pusShortId){
		sItf.pusMyShortID = pusShortId;
	}

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	void AttachExtMem(ExtMem **extmem){
		_extmem = *extmem;
	}
#endif


	void ClearRxPcktBuff(void){
		// Smazani a reinit packetoveho bufferu
		_bus->template sPckt.usRxAckEveryCntr = 0;	// Posunu citac bufferu na zacatek.

		_bus->template ucBuffActive = 0;	// Zacinam na 0. bufferu
		_bus->template sPckt.pucRxBuff = _bus->template sPckt.pucRxBuffAll_Comm[0][0];	// Zacinam na 0. bufferu na 0. prvku
		_bus->template ucSwitchTo = 0;

		_bus->template sPckt.pucRxBuffAll_Full[0] = 0;
		_bus->template sPckt.pucRxBuffAll_Full[1] = 0;
		_bus->template sPckt.pucRxBuffAll_Empty[0] = 1;
		_bus->template sPckt.pucRxBuffAll_Empty[1] = 1;

		_bus->template sPckt.ucRxCntr = 0;			// V bufferu mam nula znaku.
		_bus->template sPckt.ucRxIsrFlag = 0;		// Vymazu flag pro prijem dalsich packetu.}
	}


// ################################################################################################
// ############
// ############ 	PRIVATE
// ############
// ################################################################################################
private:
	uint32_t 			ulPom, ulPcktCnt;
	DataStructTypeDef 	sData;
	BinStructTypeDef	sBin;


	/**
	 * Funkce prevezme pozadavky na odesilani dat a pokud to jde, odesle je.
	 *
	 * Jde o to, ze funkce SendData() muze byt zavolana jeste kdyz jsou odesilana minula
	 * data a kdybych zavolal odesilani znovu, prepsal bych si promenne pod prdeli.
	 * Proto SendData pouze vytvori kopii pozadavku na odesilani a tato funkce skutecne odstartuje prenos.
	 * Tato funkce vezme posledni platne pozadavky (posledni pozadavek na prenos je vykonan, ostatni zahozeny).
	 */
	inline uint8_t SendDataCmd(uint8_t * pucData, uint32_t ulLength, uint16_t usTargetShortID, DataTypes eType, uint8_t ucBin) {
		if(sData.ucCmdProc == 0){
			return 2;
		}
		sData.ucCmdProc = 0;
		BUSDBG("ucTxActive=%d, ulLength=%d \n", _bus->template ucTxActive, ulLength);


		if ((_bus->template ucTxActive == 0) && (ulLength != 0) && (pucData != NULL)){
			_bus->template ucTxActive = 1;

			_tout->lLastAck = (int32_t)_tout->read_ms();


			//srand(time(NULL));
			/*if(sData.eType == TYPE_EXCHANGE_ID){
				_bus->template sPckt.uiTxID = 0;
			}else{
				_bus->template sPckt.uiTxID = (uint16_t)1234 +  rand();	//(0x1234 + rand()/1024);
			}*/

			_bus->template sPckt.ucRxIsrFlag = 0;
			_bus->template sPckt.ucRxCntr = 0;


			_bus->template sPckt.ucWaitForAck = 0;

			_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;
			_bus->template sPckt.usRxAckEveryCntr = 0;
			_bus->template sPckt.usTxAckEveryCntr = 0;
			//_bus->template sPckt.pucRxBuff = _bus->template sPckt.pucRxBuffAll[0];

			// Nastavim si pointer na pouzivany Rx buffer, tj. if(ISR plni 0){ ja tady ctu 1}
			if(_bus->template ucBuffActive == 0){
				_bus->template sPckt.pucRxBuffFull = _bus->template sPckt.pucRxBuffAll_Comm[1][0];
			}else{
				_bus->template sPckt.pucRxBuffFull = _bus->template sPckt.pucRxBuffAll_Comm[0][0];
			}

			sData.uiTxPcktCntr = 0;
			sData.uiTxPcktCntAll = GetPcktCntAll(ulLength);
			sData.ulRxDataCntr = 0;
			sData.lLastValidAckNum = -1;
			sData.ulBinOffset = 0;		// Nula, aby pri odesilani beznych dat (ne binarky) byla spravne posunuta adresa.
			sData.uiTxAttemptCntr = 0;

			// Prevezmu pozadavky do interni struktury.
			sData.pucTxData = pucData;
			sData.ulTxDataLen = ulLength;
			sItf.usShortIdTx = usTargetShortID;
			sData.eType = eType;
			sData.ucBinActive = ucBin;

			BUSDBG("SendDataCmd: %dB, %dpckts, lLastAck=%d\n\r", ulLength, sData.uiTxPcktCntAll, _tout->lLastAck);

			return 0;
		}else{
			return 1;
		}
	}



	//####################################################
	//####################################################
	//####################################################
	//####################################################
	// Odsud nize byl define PRTCLDBG

	/**
	 * Pri prijmu prvniho packetu rozhoduju, jestli se cela data vejdou do jednoho bufferu,
	 * nebo ejstli musim prijmat na casti.
	 * Tato funkce vyhodnoti delku packetu a podle toho nastavi buffery pro dany typ prijmu.
	 */
	void inline StateMachineRxPrepareBuffers(void){
		// Data se nevejdou do Rx bufferu, zacnu to resit.
		if((GetPcktLength(_bus->template sPckt.pucRxBuffFull) > DATA_RX_SIZE_BUFF)){
			sData.pucRxDataA = &sData.pucRxData[0];		// Definuju si dilci buffery
			sData.pucRxDataB = &sData.pucRxData[DATA_RX_SIZE_BUFF/2]; // Definuju si dilci buffery
			sData.pucRxDataWork = sData.pucRxDataA;		// Pocatecni buffer je tento
			sData.ulRxBuffSize = DATA_RX_SIZE_BUFF/2;	// Pracovni kapacita bufferu.

			// Zavolam callback pro indikaci dlouhych dat.
			if(sItf.pfCallbackRxLongData != NULL){
				(*sItf.pfCallbackRxLongData)();
			}
		}else{
			sData.pucRxDataWork = sData.pucRxData;		// Standartni buffer.
			sData.pucRxDataA = NULL;					// Musi byt, kontroluju nize.
			sData.pucRxDataB = NULL;					// Musi byt, kontroluju nize.
			sData.ulRxBuffSize = DATA_RX_SIZE_BUFF;		// Pracovni kapacita bufferu.
		}
	}


	/**
	 * Pri zpracovani noveho packetu se divam, jestli se mi jeho datovou cast povede ulozit do rx bufferu.
	 * Zejmena pro dlouha data to znamena prepinat BuffA/BuffB a o beznych dat je zde kontrola na preteceni rxbufferu.
	 */
	void inline StateMachineRxManageBuffers(void){
		// Jedu v rezimu dlouhych dat? Multibuffer podporu obslouzim.
		if(sData.pucRxDataA != NULL){
			// Predchozi data si uzivatal v Callbacku nevyzvedl? Pak dojde ke ztrate dat - data prepisu.
			if((sItf.ucRxFlag == 1) && (sItf.pfCallbackOverFlow != NULL)){
				(*sItf.pfCallbackOverFlow)();	// Zavolam callback pro preteceni bufferu a ztratu dat.
				BUSDBG("[RX] Multibuffer - Strop Rx bufferu.\n\r");

			}
			// Do ted pracuju s BuffA (sem jsem zapisoval data), presunu se na BuffB (z toho si data uzivatel cetl).
			if(sData.pucRxDataWork == sData.pucRxDataA){
				sData.pucRxDataWork = sData.pucRxDataB; 	// Presun pointeru na druhy buffer
				sItf.ulRxDataSize = sData.ulRxDataCntr; // Zverejnim pocet dat v puvodnim bufferu.
				sItf.pucRxData = sData.pucRxDataA;		// Zverejnim pointer na data.
				BUSDBG("[RX] Multibuffer - Switch to Buff B.\n\r");

			}else{
				sData.pucRxDataWork = sData.pucRxDataA; 	// Presun pointeru na druhy buffer
				sItf.ulRxDataSize = sData.ulRxDataCntr; // Zverejnim pocet dat v puvodnim bufferu.
				sItf.pucRxData = sData.pucRxDataB;		// Zverejnim pointer na data.
				BUSDBG("[RX] Multibuffer - Switch to Buff A.\n\r");
			}

			sData.ulRxDataCntr = 0;					// Vynuluju citac prac. bufferu.
			sItf.ucRxFlag = 1;						// Info, ze jsou data neprectena.



			// Zavolam systemovy callback pro vyzvednuti dilcich dat.
			sData.pfRxLongPartSystem_function_pointer.call(sData.eType);	// TODO kontrola nulovosti pointeru

			/*if(sItf.pfCallbackRxLongPart != NULL){
				(*sItf.pfCallbackRxLongPart)();	// Zavolam callback pro vyzvednuti dilcich dat.
			}*/
		}else{ // Tato vetev by se nikdy nemela stat, ptz velka data jedou pres multi buffer a vsechno ostatni se musi do rx bufferu vejit
			sData.ulRxDataCntr = 0;	// zacnu zapisovat zad od zacatku (nesmi mi buffer nikdy pretect!).
			BUSDBG("[RX] Single - Strop Rx bufferu.\n\r");
		}
	}


	/**
	 * Prepise datovou cast packetu do Rx bufferu.
	 * Buffer je urcen pointerem pucRxDataWork, ktery je odlisny pro typ prenosu - kratka/dlouha data.
	 */
	void inline StateMachineRxSavePckt(uint32_t ulDataLen){
		memcpy((void *)&sData.pucRxDataWork[sData.ulRxDataCntr], (const void*)&(_bus->template sPckt.pucRxBuffFull[7]), ulDataLen); // Prekopiruju cista data.
		sData.ulRxDataCntr += ulDataLen;	// Inkrementuju si citac v Rx bufferu dat.
		_bus->template sPckt.ucRxIsrFlag = 0;				// Az po prekopirovani dat vymazu flag pro prijem dalsich packetu
	}


	/**
	 * Funkce volana po uspesnem prijmu posledniho packetu
	 */
	void StateMachineRxCompleted(uint8_t ucCall){
		sData.pucRxDataWork[sData.ulRxDataCntr] = '\0';
		sItf.ulRxDataSize = sData.ulRxDataCntr; 	// Zverejnim pocet dat v puvodnim bufferu.
		sItf.pucRxData = sData.pucRxDataWork;		// Zverejnim pointer na data.
		sItf.ucRxFlag = 1;							// Nastavim flag, uzivatel ho po vyzvednuti dat smaze.

		// Pripravim RX cast pro dalsi vymenu dat.
		_bus->template sPckt.ucRxIsrFlag = 0;
		_bus->template sPckt.ucRxCntr = 0;
		sData.ulRxDataCntr = 0;
		sData.lLastValidAckNum = -1;

		_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;
		//_bus->template sPckt.usRxAckEveryCntr = 0;
		_bus->template sPckt.usTxAckEveryCntr = 0;
		//_bus->template sPckt.pucRxBuff = _bus->template sPckt.pucRxBuffAll[0];

		// Nastavim si pointer na pouzivany Rx buffer, tj. if(ISR plni 0){ ja tady ctu 1}
		if(_bus->template ucBuffActive == 0){
			_bus->template sPckt.pucRxBuffFull = _bus->template sPckt.pucRxBuffAll_Comm[1][0];
		}else{
			_bus->template sPckt.pucRxBuffFull = _bus->template sPckt.pucRxBuffAll_Comm[0][0];
		}

		sData.ulBinOffset = 0;
		sData.uiTxAttemptCntr = 0;

		// Zavolam callback
		if(ucCall == 1){
			sData.pfRxFinishedSystem_function_pointer.call(sData.eType);	// TODO kontrola nulovosti pointeru
		}
	}


	/**
	 * Funkce volana po uspesnem odeslani posledniho packetu
	 */
	void StateMachineTxCompleted(uint8_t ucCall){
		// Pripravim TX cast pro dalsi vymenu dat.
		sData.uiTxPcktCntr = 0;
		sData.lLastValidAckNum  = -1;	// FIX na -1, v initu je taky -1 a ne 0;
		sData.uiTxAttemptCntr = 0;

		_bus->template sPckt.usRxAckEveryCntr = 0;
		_bus->template sPckt.usTxAckEveryCntr = 0;

		_bus->template ucTxActive = 0;
		_bus->template sPckt.uiRxIDLast = 0;
		_bus->template sPckt.ucWaitForAck = 1;
		_bus->template sPckt.ucRxCntr = 0;
		_bus->template sPckt.ucRxIsrFlag = 0;
		BUSDBG("[RX] VSECHNY PCKT ODESLANY = ted prislo posledni ACK.\n\r");

		ClearRxPcktBuff();

		// Zavolam callback
		if(ucCall == 1){
			sData.pfTxFinishedSystem_function_pointer.call(sData.eType);	// TODO kontrola nulovosti pointeru

			BUSDBG("[RX] AckEvery=%d, ucTxActive=%d\n\r", _bus->template sPckt.usAckEveryN, _bus->template ucTxActive);
		}
	}




	/**********************************************************
	 *   ____  __  __
	 *	|  _ \ \ \/ /
	 *	| |_) | \  /
	 *	|  _ <  /  \
	 *	|_| \_\/_/\_\
     *
	 * Rx state machine proces pro obsluhu funkci uartu.
	 **********************************************************/
	void inline StateMachineRx(void){
		uint8_t ucTimeOut, ucSomeDataReceived = 0;
		int16_t iPom;
		uint8_t pucAckPckt[PCKT_SIZE_ALL];

		extern DigitalOut 		red;
		extern DigitalOut 		green;

		//red = 1;
		//green = 1;


		// Poresim timeout
		ucTimeOut = abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lRxTout)) > (int32_t)TIMEOUT_RX_CLEAR_BUFF;
		if(ucTimeOut != 0){
			_tout->lRxTout = _tout->read_ms();




			//POZOR mazani zakomentovano


			// Smazani packetoveho bufferu
			//ClearRxPcktBuff();
			//BUSDBG("[RX] TIME_OUT buffery smazany (last valid ACK %d)\n\r", sData.lLastValidAckNum);
		}


		// Pokud neni prijato N novych packetu nebo predchozi data nejsou vyzvednuta, kaslu na jejich zpracovani.
	/*	if(((_bus->template sPckt.ucRxIsrFlag == 0) || (sItf.ucRxFlag == 1))){
			//BusDbg.printf((const char*)"[RX] sPckt.ucRxIsrFlag=%d, ucRxFlag=%d\n\===> return\n\r", _bus->template sPckt.ucRxIsrFlag, sItf.ucRxFlag );
			//red = 0;
			//green = 0;
			return;
		}*/




		uint8_t index;

		if(_bus->template ucBuffActive == 0){
			index = 1;
		}else{
			index = 0;
		}

		if((_bus->template sPckt.pucRxBuffAll_Full[index] == 0) || (sItf.ucRxFlag == 1)){
			//BUSDBG("Buffer empty, zde buff %d (1:%d, 2:%d)\n\r", index, _bus->template sPckt.pucRxBuffAll_Full[0], _bus->template sPckt.pucRxBuffAll_Full[1]);
			return;
		}



		// ###########################################################################
		// ### Projedu si vsechny Rx packety (je jich <= N).
		// ###########################################################################
		//for(uint8_t i = 0; i < _bus->template sPckt.usRxAckEveryCntr; i++){	//
		// Nastavim si pointer na pouzivany Rx buffer, tj. if(ISR plni 0){ ja tady ctu 1}
		for(uint8_t i = 0; i < _bus->template sPckt.pucRxBuffAll_Full[index]; i++){
			BUSDBG("\n\r[RX] pckt #%d of %d, ucRepeatTransfer = 0;=%d:\n\r", i, _bus->template sPckt.pucRxBuffAll_Full[index], _bus->template sPckt.ucRepeatTransfer);

			// Nastavim si pointer na pouzivany Rx buffer
			_bus->template sPckt.pucRxBuffFull = _bus->template sPckt.pucRxBuffAll_Comm[index][i];


			// Zkontrokluju neporusenost pcktu.
			if(IsCrcOk(_bus->template sPckt.pucRxBuffFull, PCKT_SIZE_ALL) == 0){
				BUSDBG("Poruseny pckt, continue\n\r");
				continue;	// Tento je vadny, pokracuju dalsim.
			}



			// KONTROLA ACK
			// Jsem v rezimu Tx (tzn. tato instance vysila data a prijima ACK)? Zpracovavam prichozi ACK.
			iPom = GetAcktPcktNum(&(_bus->template sPckt.pucRxBuffFull[0]), sItf.usShortIdTx);
			if((iPom >= 0) && ((_bus->template sPckt.ucWaitForAck == 1)) || (_bus->template sPckt.ucRepeatTransfer == 1)){
				BUSDBG("[RX] ACK pckt, num=%d, ShortID=%d, zpracuji ho.\n\r", iPom, GetPcktId(_bus->template sPckt.pucRxBuffFull));
				_bus->template sPckt.ucRepeatTransfer = 0;

				sData.lLastValidAckNum = iPom;				// Ulozim si cislo potvrzeneho pcktu.
				_bus->template sPckt.ucWaitForAck = 0;		// ACK packet jsem si vyzvedl je je v poradku.
				_bus->template sPckt.usTxAckEveryCntr = 0;	// TX cntr - vynuluji citac pro vyslani vice pcktu v davce (ACK po N pcktech)

				_tout->lLastAck = _tout->read_ms();

				BUSDBG("[RX] ACK cislo %d overeno (pckt celkem %d, tj. #0-#%d).\n\r", sData.lLastValidAckNum, GetPcktCntAll(sData.ulTxDataLen), GetPcktCntAll(sData.ulTxDataLen) - 1);
				// Odeslal jsem posledni packet dat?
				if(sData.lLastValidAckNum == (int32_t)(GetPcktCntAll(sData.ulTxDataLen) - 1)){
					StateMachineTxCompleted(1);
				}
				continue;	// return;
			}else{
				// ACK pckt to nebyl, je tento datovy pckt vubec pro me?
				if(GetPcktId(_bus->template sPckt.pucRxBuffFull) != *sItf.pusMyShortID){
					BUSDBG("[RX] myID=%d, pcktID=%d - tento data pckt neni muj (pom=%d, waitForAck=%d).\n\r", *sItf.pusMyShortID, GetPcktId(_bus->template sPckt.pucRxBuffFull), iPom, _bus->template sPckt.ucWaitForAck);

					_bus->template sPckt.ucWaitForAck = 0;	// Data nebyla pro me, necakam ACK
					continue;
				}
				BUSDBG("[RX] myID=%d, pcktID=%d - zpracovavam data pckt.\n\r", *sItf.pusMyShortID, GetPcktId(_bus->template sPckt.pucRxBuffFull));


			}



			// Overim, jestli prijmam ocekavany pckt (tzn. mam prijmuto 0 az 5 a ted cekam 6, nemuzu prijmout 7, 8, atp.)
			iPom = GetPcktCntr(_bus->template sPckt.pucRxBuffFull);
			if(!((iPom == (sData.lLastValidAckNum + 1)))){	//|| ((sData.lLastValidAckNum == 0) && (iPom == 0)))
				BUSDBG("[RX] Received DATA - ZAHAZUJI (cekam %d, dostal jsem %d).\n\r", sData.lLastValidAckNum  + 1, iPom);

				if((sData.lLastValidAckNum  + 1) > iPom){
					BUSDBG("[RX] Posilam vyrovnavaci ACK #%d.\n\r", iPom);

					CreateAckPckt(pucAckPckt, *(sItf.pusMyShortID), (uint32_t)iPom, TYPE_USER_DATA);
					_bus->template	SendPckt((uint8_t *)pucAckPckt, PCKT_SIZE_ALL);
				}
				continue;
			}
			sData.lLastValidAckNum = iPom;			// Poznamenam si cislo potvrzovaciho ACK.
			_tout->lRxTout = _tout->read_ms();	// Poznamenam si cas prijmu (= odlozim mazani Rx bufferu)
			BUSDBG("[RX] Received DATA pck num %d\n\r", iPom);

			// Spocitam si pocet packetu, ze kterych se data skladaji.
			ulPcktCnt = GetPcktCntAll(_bus->template sPckt.pucRxBuffFull);

			// U PRVNIHO packetu rozhoduju o zpusobu vyzvedavani dat (zvlastni situace u velmi dlouhych dat).
			if((GetPcktCntr(_bus->template sPckt.pucRxBuffFull) == 0)){
				sData.eType = GetDataType(_bus->template sPckt.pucRxBuffFull);	// Ulozim si typ dat.
				StateMachineRxPrepareBuffers();	// Pripravim buffery.
				BUSDBG("[GetDataType] First pckt, eType=%d, myID=%d, pcktID=%d.\n\r", sData.eType, *sItf.pusMyShortID, GetPcktId(_bus->template sPckt.pucRxBuffFull));
			}

			// Je aktualne prijaty packet ten POSLEDNI z celych dat? Ano, je posledni.. (-1 ptz pckty cisluju od 0 a v pcktu je jejich pocet)
			if (sData.lLastValidAckNum == (int16_t)(ulPcktCnt - 1)) {
				ulPom = (uint32_t)(GetPcktLength(_bus->template sPckt.pucRxBuffFull) - (ulPcktCnt - 1)*PCKT_SIZE_DATA); // Spocitam si, kolik bytu v poslednim packetu je opravdu datovych.
			}else{
				ulPom = PCKT_SIZE_DATA;	// Datovy packet je plne obsazeny.
			}

			BUSDBG("[RX] Buffer free space = %d/%d (%dB).\n\r", sData.ulRxBuffSize - sData.ulRxDataCntr ,sData.ulRxBuffSize, ulPom);

			// Zpusobi ulozeni aktualnich dat z packetu preteceni Rx bufferu? Ano..
			if((sData.ulRxDataCntr + ulPom) > sData.ulRxBuffSize){
				StateMachineRxManageBuffers();
			}


			// Ulozim si cista data z packetu.
			ucSomeDataReceived++;
			StateMachineRxSavePckt(ulPom);
		}	// end for loop


		// TODO
		/*
		 * J potřeba dořesit dvojity buffer pro packety. Mam to rozdelene, ale tedka nize je problem s mazanim dvojiteho bufferu. Nemuzu mu smazat cntr, když duhy z dvojice dvojitychbufferu je plne v isr a maji sidlene cntry.
		 * Potreba domyslet.
		 * Pak by taky nebylo spane, kdyby se data odesilala az pred vyskocenim z rx/tx funkce - odesilam, probiha odesilani, pak delam dalsi instukce; druhy procesor muze data prijmout a stihnout reagovat jeste nez ja si to tady dodelam.
		 * A jelikoz nemam dodelano, muzu dojit k zahozeni dat nebot ucHwIsrEnable furt zakazuje prijem - mozna to vyresi dvojity buffer
		 */

		// Pripravim si pckt buffer na prijimani dalsich dat.
		_bus->template sPckt.ucRxIsrFlag = 0;		// Smazu flag, ze jsem zpracoval vsechna data v pcktech.
		_bus->template sPckt.usRxAckEveryCntr = 0;	// Citac pckt Rx bufferu musi zacinat od 0.
		//_bus->template sPckt.pucRxBuff = _bus->template sPckt.pucRxBuffAll[0];	// Pracovni buffer je nulty buffer.
		_bus->template sPckt.ucRxCntr = 0;			// Pripraveny buffer zacnu plnit od pocatku.
		_bus->template sPckt.ucHwIsrEnable = 1;		// NAKONEC, povolim prijem dalsich znaku


		// Data jsem si zpracoval
		_bus->template sPckt.pucRxBuffAll_Empty[index] = 1;
		_bus->template sPckt.pucRxBuffAll_Full[index] = 0;




		// Pokud v packetech nebyla data, koncim ve funkci.
		if(ucSomeDataReceived == 0){
			//green = 0;
			return;
		}


		// V pcktech data byla, poslu ACK, ze jsem data prijal (kdyz byl 1 z 3 data pcktu vadny, hold poslu ack jen na ty dva)
		// Idelane se ACk posila pouze 1x za N pcktu.
		CreateAckPckt(pucAckPckt, *(sItf.pusMyShortID), (uint32_t)sData.lLastValidAckNum, TYPE_USER_DATA);
		_bus->template	SendPckt((uint8_t *)pucAckPckt, PCKT_SIZE_ALL);
		BUSDBG("[RX] ACK send (%d, %d)\n\r", sData.lLastValidAckNum, (uint16_t)(ulPcktCnt - 1));


		// Spocitam, kolik DATOVYCH pcktu jeste budu prijimat. Pokud mene nez N, musim to ocekavat.
		_bus->template sPckt.usAckEveryN  = ulPcktCnt - sData.lLastValidAckNum - 1;		// Kolik pcktu mi chybi prijimout.
		if(_bus->template sPckt.usAckEveryN > PCKT_ACK_EVERY){
			_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;							// Prijimat budu max N pcktu.
		}
		BUSDBG("[RX] Budu sem dorucovat %d pcktu.\n\r", _bus->template sPckt.usAckEveryN);


		// Po dokonceni prijmu vsech DATOVYCH packetu transakci zakoncim callbackem a reinitem promennych.
		if(_bus->template sPckt.usAckEveryN == 0){
			StateMachineRxCompleted(1);
		}

		//green = 0;
	}



	/**********************************************************
	 * ########    ##  ##
	 *    ##        ####
	 *    ##         ##
	 *    ##        ####
	 *    ##       ##  ##
	 * State machine - odesilani packetu z MCU
	 **********************************************************/
	void inline StateMachineTx(void){
		uint8_t ucTout, ucTout2;


		extern DigitalOut 		red;
		extern DigitalOut 		green;

		//green = 1;

		// Mam prikazano od uzivatele zacit s prenosem novych dat? Pokud ano, prenos zde zahajim.
		SendDataCmd(sData.pucCmdData, sData.ulCmdLength, sData.usCmdShortIdTx, sData.eCmdType, sData.ucCmdBinActive);


		// Pokud vysilam, zacnu vykonavat prikazy.
		if(_bus->template ucTxActive == 1){

			// Kontrola vyprseni timeoutu (na prijeti ACK k poslednimu odeslanemu pcktu), na ACK cekam max TIMEOUT_TX_REPEAT_DELAY
			ucTout = abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lLastAck)) > (int32_t)TIMEOUT_TX_REPEAT_DELAY;
			if(ucTout != 0){ // Timeout vyprsel? Ano..
				//BUSDBG("[TX] Vyprsel TIMEOUT na ACK, posledni zname ACK je %d.\n\r", sData.lLastValidAckNum );
				//BUSDBG("[TX] TIMEOUT %d - %d >  %d, abs(%d), vysl=%d.\n\r", (int32_t)_tout->read_ms(),  (int32_t)_tout->lLastAck, (int32_t)TIMEOUT_TX_REPEAT_DELAY, abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lLastAck)), ucTout);
				_bus->template sPckt.ucWaitForAck = 0;	// Reknu, ze chci zopakovat posledni vysilana data (nize me to pusti do znovu odeslani).
				sData.uiTxPcktCntr = sData.lLastValidAckNum + 1 + sData.uiTxSubCntr; 		// +1, ptz chci opakovat pckt nasledujici po pcktu jehoz ACK jsem obdrzel.

				// Opakovat to nebudu kontinualne, ale v davkach s periodou TIMEOUT_TX_REPEAT_PERIOD
				ucTout2 = abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lResendTime)) > (int32_t)TIMEOUT_TX_REPEAT_PERIOD;
				if(ucTout2 != 0){   // Chci vyslat packety znovu.
					// Hodnota citace rika, ktery pckt se bude vysilat a po mnozstvi PCKT_ACK_EVERY se pocka zase TIMEOUT_TX_REPEAT_PERIOD.
					// Vysilat budu pckt cislo <potvrzeno ACK> + ulSubCntr (vysilani s potvrzovanim kazdych N pcktu)
					if(sData.uiTxSubCntr == PCKT_ACK_EVERY - 1){
						_tout->lResendTime = _tout->read_ms();
						sData.uiTxSubCntr = 0;
					}else{
						sData.uiTxSubCntr++;
					}

					// Pohlidam si pocet pokusu o vyslani
					if(sData.uiTxAttemptCntr > TIMEOUT_ATTEMPT_CNT - 2){
						StateMachineTxCompleted(0);	// Pri prekroceni ukoncim vysilani.
						BUSDBG("[TX] Toto byl posledni pokus o opakovane vyslani.\n\r");

						if(sItf.pfCallbackTxFailed != NULL){
							(*sItf.pfCallbackTxFailed)();
						}
					}
					sData.uiTxAttemptCntr++;
					ClearRxPcktBuff();
					BUSDBG("[TX] uiTxAttemptCntr %d/%d.\n\r", sData.uiTxAttemptCntr, TIMEOUT_ATTEMPT_CNT);
				}else{
					//green = 0;
					return;  // S opakovanym vysilanim pockam na uplynuti timeoutu.
				}
			}




			// Pokud vysilam data z MCU, muzu vysilat jen iff necekam na provedeni ACK.
			// BusDbg.printf((const char*)"[TX] Info %d, %d, %d, %d.\n\r", _bus->template ucTxActive, _bus->template sPckt.ucWaitForAck, sData.lLastValidAckNum, GetPcktCntAll(sData.ulTxDataLen) - 1);
			if(((_bus->template sPckt.ucWaitForAck == 0) ) && (sData.lLastValidAckNum < (int32_t)(GetPcktCntAll(sData.ulTxDataLen) - 1))){
				BUSDBG("[TX] Entered, AckWait=%d, %d/%d.\n\r", _bus->template sPckt.ucWaitForAck, _bus->template sPckt.usTxAckEveryCntr, _bus->template sPckt.usAckEveryN);


				// Prenos binarky (jeji nacteni z FLASHky)
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
				if((sData.ucBinActive == 1)){
					BUSDBG("BIN ted budu odesilat: uiTxPcktCntr=%d, send=%d/%dB, off=%dB\n\r", sData.uiTxPcktCntr, sData.uiTxPcktCntr*PCKT_SIZE_DATA, BIN_BLOCK_SIZE * sBin.uiBlockCntr , sData.ulBinOffset);

					// Rozhodnu se, jestli data (co tedka budu posilat) uz prekroci velikost rozsah aktualniho BIN_BLOCK_SIZE
					//if(((sData.uiTxPcktCntr*PCKT_SIZE_DATA*PCKT_ACK_EVERY - sData.ulBinOffset) >= (BIN_BLOCK_SIZE * sBin.uiBlockCntr)) && (sData.uiTxPcktCntr  > 0)){
					if(sData.uiTxPcktCntr >= (BIN_BLOCK_CONST * PCKT_ACK_EVERY * (sBin.uiBlockCntr))){
						if(sBin.uiBlockCntr == sBin.uiBlockTotalCnt){
							BUSDBG("BIN vsechny bloky odeslane.\n\r");
						}
						// Nacist nova a odecist presah z prvnich dat (spojit za sebe)
						sData.ulBinOffset = BIN_BLOCK_SIZE * sBin.uiBlockCntr;	// Potrebuji nize, abych do CreatePckt nasypal spravna data (= offset adresy v ramce)
						sBin.uiBlockCntr++;
						_extmem->read_data(EXTPART_DEVICE_FIRMWARE, sData.ulBinOffset, sBin.pucBin, BIN_BLOCK_SIZE);

	                    sData.pucTxData = sBin.pucBin;

#ifdef PRTCLDBG_FW
						BUSDBG("BIN Nacitam nova data (%dB):\n\r",  BIN_BLOCK_SIZE);
						for(uint32_t i = 0; i < BIN_BLOCK_SIZE; i++){
							BUSDBG("%c,", sBin.pucBin[i]);
						}
#endif

					}
				}
#endif

				// Odeslu dalsi packet
				_bus->template sPckt.uiTxID = sItf.usShortIdTx;
				CreateDataPckt(_bus->template sPckt.pucTxBuff, _bus->template sPckt.uiTxID,  sData.ulTxDataLen, sData.uiTxPcktCntr, &(sData.pucTxData[sData.uiTxPcktCntr * PCKT_SIZE_DATA - sData.ulBinOffset]), PCKT_SIZE_DATA, sData.eType);
				_bus->template	SendPckt(_bus->template sPckt.pucTxBuff, PCKT_SIZE_ALL);
				sData.uiTxPcktCntr++;	// Posunu se o jeden pckt dal.
				_bus->template sPckt.uiRxIDLast = _bus->template sPckt.uiTxID;

				// Vyprsel timeout? Ano..
				if(ucTout != 0){
					_bus->template sPckt.ucRepeatTransfer = 1;
					BUSDBG(" WaitForAck=%d, neco=%d\n\r", _bus->template sPckt.ucWaitForAck , _bus->template sPckt.ucRepeatTransfer);
					return;
				}

				// Pokud uz jsem odeslal N packetu, budu cekat na vyrizeni ACK.
				_bus->template sPckt.usTxAckEveryCntr++;	// Posunu se o jedno ACK
				if(_bus->template sPckt.usTxAckEveryCntr == _bus->template sPckt.usAckEveryN){
					_bus->template sPckt.ucWaitForAck = 1;
				}


				// Odeslal jsem posledni packet dat? Pripravim se na zpracovani psledniho ACK..
				if((sData.uiTxPcktCntr) == GetPcktCntAll(sData.ulTxDataLen)){
					_bus->template sPckt.ucWaitForAck = 1;
					BUSDBG("[TX] Prave jsem odeslal posledni data pckt.\n\r");
				}
			}
		}
		//green = 0;
	}




	// ################################################################################################
	// ############
	// ############ 	POMOCNE CAST (veci puvodne z interface_serial.cpp)
	// ############
	// ################################################################################################

	/**
	* Spocita a vrati CRC.
	*
	* @param pucData
	* @param ucLength - pocet datovych bytu
	* @return vysledek
	*/
	uint8_t CalcCrc(const volatile uint8_t* pucData, const uint16_t ucLength) const{
		uint8_t ucCrcCalculated = 0xAA;
		uint16_t i;

		//BusDbg.printf("CRC data: ");
		for(i = 0; i < ucLength; i++){
			ucCrcCalculated += pucData[i];
		//	BusDbg.printf("0x%02X, ", pucData[i] );
		}
		//BusDbg.printf("\n\r");
		return ucCrcCalculated;
	}


	/**
	* Spocita CRC a overi, jestli v CRC sedi s vypoctenym.
	*
	* @param pucData - data i s CRC bytem
	* @param ucLength - pocet datovych bytu vcetne CRC bytu (tzn delka celeho paketu)
	* @return 0/1
	*/
	uint8_t IsCrcOk(const volatile uint8_t* pucData, const uint16_t ucLength) const {
		/*BusDbg.printf("Data in CRC (len=%dB)\n\r   Data:", ucLength);

		for(uint32_t i = 0; i < ucLength; i++){
			BusDbg.printf("0x%02X, ", pucData[i]);
		}
		BusDbg.printf("\n\d");
		 */


		/*#ifdef PRTCLDBG_DD
		BusDbg.printf("[IsCrcOk] get=0x%02X, calc=0x%02X.\n\r", (uint8_t)pucData[ucLength - 1], (uint8_t)CalcCrc(pucData, ucLength - 1));
		#endif*/
		return CalcCrc(pucData, ucLength - 1) == (uint8_t)(pucData[ucLength - 1]) ? 1 : 0;
	}


	uint16_t GetPcktId(const volatile uint8_t * pcData) const{
		return (pcData[0] << 8) + pcData[1];
	}

	uint16_t GetPcktLength(const volatile uint8_t * pcData) const{
		uint32_t lLength = (pcData[2] << 24) + (pcData[3] << 16) + (pcData[4] << 8) + (pcData[5]);
		return (uint16_t) (lLength >> 14);
	}

	uint32_t GetPcktCntr(const volatile uint8_t * pcData) const{
		uint32_t lLength = (pcData[2] << 24) + (pcData[3] << 16) + (pcData[4] << 8) + (pcData[5]);
		return (uint32_t) (lLength & 0x3FFF);
	}


	DataTypes GetDataType(const volatile uint8_t * pcData) const{
		return (DataTypes)pcData[6];
	}


	uint32_t GetPcktCntAll(const volatile uint8_t * pcData) const{
		uint32_t uiPcktDataLength = GetPcktLength(pcData);
		uint32_t uiPcktCntAll = uiPcktDataLength / PCKT_SIZE_DATA;

		if ((uiPcktCntAll * PCKT_SIZE_DATA) != uiPcktDataLength) {
			uiPcktCntAll++;
		}
		//Bus1.printf((const char*)"ALL %d, %d\n\r", uiPcktDataLength, uiPcktCntAll);
		return uiPcktCntAll;
	}

	uint32_t GetPcktCntAll(volatile uint32_t  ulLength) const{
		uint32_t uiPcktCntAll = ulLength / PCKT_SIZE_DATA;

		if ((uiPcktCntAll * PCKT_SIZE_DATA) != ulLength) {
			uiPcktCntAll++;
		}
		return uiPcktCntAll;
	}



	/**
	 * Funkce vytvori jeden datovy packet s definovanou strukturou.
	 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
	 * @param uiID - Short ID prijemce dat
	 * @param uiLenLength - celkova delka dat (napric vsemi packetu, kdyz jsou data rozdelena na vice packetu), v Bytech
	 * @param uiLenCntr - pocitadlo packetu, tj. poradove cislo packetu. Zacina od nuly.
	 * @param pucData - pointer na cista data k odeslani
	 * @param uiDataLength - kolik z cistych dat se nakopiruje do packetu (pozor, ma vliv na delku packetu a nejde o celkovou delku dat)
	 * @param ucType - typ prenasenych dat
	 */
	void CreateDataPckt(uint8_t * pucPckt, uint16_t uiID, uint32_t uiLenLength, uint32_t uiLenCntr, const uint8_t* pucData, uint16_t uiDataLength, DataTypes ucType) {
		uint32_t uiPom;


		pucPckt[0] = (uint8_t) ((uiID >> 8) & 0xFF);   // MSB
		pucPckt[1] = (uint8_t) ((uiID >> 0) & 0xFF);

		uiPom = (uiLenLength << 14) + uiLenCntr;
		pucPckt[2] = (uint8_t) ((uiPom >> 24) & 0xFF);  // MSB
		pucPckt[3] = (uint8_t) ((uiPom >> 16) & 0xFF);
		pucPckt[4] = (uint8_t) ((uiPom >> 8) & 0xFF);
		pucPckt[5] = (uint8_t) ((uiPom >> 0) & 0xFF);

		pucPckt[6] = (uint8_t)ucType;	// Typ prenasenych dat

		memcpy(&pucPckt[7], pucData, uiDataLength);

		pucPckt[31] = CalcCrc(pucPckt, PCKT_SIZE_ALL - 1);

		BUSDBG("[CreateDataPckt] uiID=%d, uiLenLength=%d, uiLenCntr=%d/%d, uiDataLength=%d, CRC=0x%2X\n\r", uiID, uiLenLength, uiLenCntr, GetPcktCntAll(pucPckt), uiDataLength,  pucPckt[31]);

		//wait_ms(1);
		//wait_us(220); // Delay asi nejmene periodu volani StateMachine
	}


	/**
	 * Funkce vygeneruje ACK packet dle zadanych parametru.
	 * Struktura packetu je stejna jako u ostatnich packetu, jen datova cast je touto funkci definovana.
	 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
	 * @param uiID - FIXME
	 * @param uiRxExpectedPcktNum - cislo packetu, na ktery posilam ACK (= uiLenCntr potvrzovaneho pcktu)
	 * @param ucType - typ prenasenych dat
	 */
	void CreateAckPckt(uint8_t * pucPckt, uint16_t uiID, uint32_t uiRxExpectedPcktNum, DataTypes ucType){
		static uint8_t pucTxt[PCKT_SIZE_DATA];

		pucTxt[0] = 'A';
		pucTxt[1] = 'C';
		pucTxt[2] = 'K';
		pucTxt[3] = (uint8_t) ((uiRxExpectedPcktNum >> 8) & 0xFF);   // MSB;
		pucTxt[4] = (uint8_t) ((uiRxExpectedPcktNum >> 0) & 0xFF);
		pucTxt[5] = (uint8_t) ((uiID >> 8) & 0xFF);   // MSB;
		pucTxt[6] = (uint8_t) ((uiID >> 0) & 0xFF);
		pucTxt[7] = 0;	// Dal uz muze byt cokoliv
		BUSDBG("ACK-");
		CreateDataPckt(pucPckt, SHORT_ID_ACK, PCKT_ACK_LENGTH, 0, (uint8_t *)pucTxt, PCKT_ACK_LENGTH, ucType);
	}



	/*
	 * Pokud je ACK packet v poradku, vrati nulu. Pokud chyba, vraci 1.
	 * @param pucPcktData - pointer na cely packet
	 * @param uiExpectedCntr - overovane cislo packetu
	 *
	 */
	int16_t ValidateAckPckt(const uint8_t * pucPcktData, uint16_t uiExpectedCntr) {
		//BusDbg.printf((const char*)"RCVD ACK: %c,%c,%c,0x%02X,0x%02X", pucPcktData[0],pucPcktData[1],pucPcktData[2],pucPcktData[3],pucPcktData[4]);

		if(((pucPcktData[0] != 'A') || (pucPcktData[1] != 'C') || (pucPcktData[2] != 'K')) || ((((pucPcktData[3] << 8) + pucPcktData[4]) != uiExpectedCntr))){
			//BUSDBG("RCVD ACK: %c,%c,%c,0x%02X,0x%02X", pucPcktData[0],pucPcktData[1],pucPcktData[2],pucPcktData[3],pucPcktData[4]);
			return (int16_t)((pucPcktData[3] << 8) + pucPcktData[4]);
		}
		return -1;
	}


	/**
	 * Zkontroluje, jestli packet splnuje strukturu ACK packetu a vraci cislo potvrzovaneho datoveho packetu.
	 * Offset 7 je posun v packetu na datovou cast, jednotlive byty pak odpovidaji strukture definovane v CreateAckPckt()
	 * @param pucPcktData - pointer na cely packet
	 */
	int16_t GetAcktPcktNum(const volatile uint8_t * pucPcktData, uint16_t usExpectedShortId) const{
		//BusDbg.printf((const char*)"RCVD ACK: %c,%c,%c,0x%02X,0x%02X", pucPcktData[0],pucPcktData[1],pucPcktData[2],pucPcktData[3],pucPcktData[4]);

		if(((pucPcktData[0 + 7] != 'A') || (pucPcktData[1 + 7] != 'C') || (pucPcktData[2 + 7] != 'K'))
				|| (GetPcktLength(pucPcktData) != PCKT_ACK_LENGTH)){
				//|| (((pucPcktData[5 + 7] << 8)+ pucPcktData[6 + 7]) != usExpectedShortId)){


			//BusDbg.printf((const char*)"ACk neplatne, SHORT ID get=%d, exp=%d\n\r", ((pucPcktData[5 + 7] << 8) + pucPcktData[6 + 7]), usExpectedShortId);
			return -1;
		}

		if((((pucPcktData[5 + 7] << 8)+ pucPcktData[6 + 7]) != usExpectedShortId)){
			BusDbg.printf((const char*)"ACk neplatne, SHORT ID get=%d, exp=%d\n\r", ((pucPcktData[5 + 7] << 8) + pucPcktData[6 + 7]), usExpectedShortId);
			return -1;
		}
		return (int16_t)((pucPcktData[3 + 7] << 8) + pucPcktData[4 + 7]);
	}


	uint8_t ReceivedPckt(const uint8_t * pucPcktData, uint16_t uiPckLength, uint16_t* uiPcktLastId, uint16_t uiPcktBaseNum, uint16_t uiAckEveryN, uint16_t uiExpectedCntr) {
		// Zkontroluju CRC packetu
		if(IsCrcOk(pucPcktData, uiPckLength) == 0){
			BUSDBG("Nesedi CRC packetu.\n\r");
			return 1;
		}

		int pom = uiPcktBaseNum + uiExpectedCntr;

		BUSDBG("[ReceivedPckt] uiPckLength=%d, uiPcktLastId=%d, pom=%d, uiExpectedCntr=%d\n\r", uiPckLength, *uiPcktLastId, pom, uiExpectedCntr);

		if ((*uiPcktLastId == GetPcktId(pucPcktData)) || (GetPcktCntr(pucPcktData) == 0)) {
			*uiPcktLastId = GetPcktId(pucPcktData);

			return 0;

			if (uiExpectedCntr == GetPcktCntr(pucPcktData)) {
				BUSDBG("###### Prijat packet cislo %d.######\n\r", pom);
				return 0;
			} else {
				BUSDBG("Nesedi PcktCntr, uiExpectedCntr=%d, GetPcktCntr=%d\n\r",  uiExpectedCntr,  GetPcktCntr(pucPcktData));
				return 2;
			}

		} else {
			BUSDBG("Nesedi ID pcktu.\n\r");
			return 3;
		}
	}
};

#endif /* PROTOCOL_H */

