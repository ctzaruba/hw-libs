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

#include "ByzanceMacros.h"
#include "support_functions.h"
#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "ProtocolBasePcktBuff.h"
#include "RTOS.h"

#if defined(TARGET_BYZANCE_YODAG2)
#include "ExtMem.h"
#include "extmem_config.h"
#include "mbed.h"
#endif


//#define PRTCLDBG_FW



enum ENUM_BASE_STATES : uint8_t{
	BASE_STATE_READY = 0, 		// Volno, nevysila ani neprijima.
	BASE_STATE_BUSY_TX,			// Obsazeno vysilanim.
	BASE_STATE_BUSY_RX			// Obsazeno prijmem.
};


// Struktura pro cista prijata data.
typedef struct PureRxDataStruct{
	uint8_t					data[DATA_RX_SIZE_BUFF];	// Dvojita pamet pro cista data prijmuta behem jedne transakce.
	uint32_t				data_buff_filled;			// Aktualni obsazenost pracovniho bufferu.
	int16_t					src_short_id;				// Short ID odesilatele dat.
	bool					picked_up;					// Byla uz data vyzvednuta vyssi vrstvou?
	uint32_t				time;						// Cas, kdy byla struktura pripravena k vyzvednuti.
}PureRxDataStructTypeDef;


// Struktura pro odesilana data.
typedef struct PureTxDataStruct{
	uint8_t					data[DATA_RX_SIZE_BUFF];	// Cista data k odeslani behem jedne transakce.
	uint16_t				data_len;					// Delka cistych  dat k odeslani.
	int16_t					dst_short_id;				// Short ID prijemce dat.
	int16_t					last_valid_pckt_num;		// Cislo posledniho prijateho ACK pcktu.
	int16_t					pckt_repeat_cntr;			// Kolikrat jsem opakoval vysilani pcktu.
}PureTxDataStructTypeDef;




// Struktura pro data vyuzivana v ramci jednoho packetu
typedef struct TransactionStruct{
	ProtocolBasePcktBuff 	pckt_buff_array[2];				// Prijimaci buffery na pckty.
	ProtocolBasePcktBuff 	*pckt_buff_working = NULL;		// Pointer na pracovni prijimaci buffer pcktu.

	PureTxDataStructTypeDef tx_data;

	int16_t					rx_last_data_pckt_num;				// Cislo poslednihi prijateho pcktu.

	PureRxDataStructTypeDef	rx_data[2];						// Struktury s cistymi prijatymi daty.
	PureRxDataStructTypeDef	*rx_data_work;					// Pointer n aktualni pracovni strukturu.


	bool					wait_for_ack;				// Rika, jestli tato instance ted ceka na ACK pckt.
	ENUM_BASE_STATES		state;						// Rika, jestli odesilam, prijimam a nebo mam volno.

}TransactionStructTypeDef;



// Struktura pro data vyuzivana v ramci jednoho packetu
typedef struct PcktStruct{
	//uint8_t 				pucTxBuff[PCKT_SIZE_ALL + 2];
	uint8_t 				pucTxBinBuff[BIN_BLOCK_SIZE + 10];

	ProtocolBasePcktBuff 	NewBuff[2];
	ProtocolBasePcktBuff 	*NewBuffPtrISR = NULL;

	volatile uint16_t 		usAckEveryN;
	volatile uint16_t 		usRxAckEveryCntr;
	volatile uint16_t 		usTxAckEveryCntr;
	volatile uint8_t 		ucRepeatTransfer;

	volatile uint16_t 		uiRxIDLast;		// ID packetu.
	volatile uint8_t		ucWaitForAck;	// Info ridici prijimani ACK u instance, ktera prave odesla data.
}PcktStructTypeDef;




typedef struct ItfStruct{
	// Cast pro vymenu dat s nadrazenou vrstvou
	uint8_t		*pucRxData = NULL;		// Data prijata od zarizeni s ID usRxShortId.
	uint32_t	ulRxDataLen;			// Aktualni delka prichozich dat.
	bool		ucRxFlag;				// Aplikace nastavuje sama do 1, uzivatel po vyzvednuti dat nastavi 0.
	uint16_t	usSrcID;				// ID zarizeni, od ktereho data prisla.
    int16_t 	*psMyShortID = NULL;	// Pointer na moje vlastni short ID (prijimam pckty s timto ID)
    int16_t 	usShortIdTx;			// Na takove short ID chci pckty odesilat.

    Callback<void(DataTypes, int16_t)> 			core_callback_rx_finished;
    Callback<void(DataTypes)> 					core_callback_tx_finished;
    Callback<void(DataTypes, int32_t)> 			core_callback_rx_long_data;
    Callback<void(DataTypes)> 					core_callback_rx_long_part;
    Callback<void(void)> 						core_callback_overflow;
    Callback<void(DataTypes, bool, int16_t)> 	core_callback_tx_failed;

}ItfStructTypeDef;


// Struktura pro prenos binarky
typedef struct BinStruct{
	uint8_t 	pucBin[BIN_BLOCK_SIZE];	// Prostor pro cas binarky
	uint32_t	uiBinTotalSize;			// Celkova velikost binarky v B
	uint32_t	uiBlockCntr;			// Citac poctu prenesenych bloku
	uint32_t	uiBlockTotalCnt;		// Celkovy pocet bloku binarky
}BinStructTypeDef;





// Struktura nadrazena packetum, zastresuje cela vysilana data
typedef struct DataStruct{
	uint16_t	uiTxPcktCntr;		// Kolik packetu z dat jsem uz odeslal.
	uint16_t	uiTxPcktCntAll;		// Celkovy pocet packetu v datech.
	uint16_t 	uiTxSubCntr;		// Pocitadlo pcktu pri odesilani s potvrzenim az po N.
	uint16_t 	uiTxAttemptCntr;	// Pocitadlo pokusu o vyslani dat.


	int32_t		lLastValidAckNum;	// Cislo posledniho korektne prijateho ACK
	int16_t		sLastDataRxId;		// Short ID posledniho data pcktu (= idealne pckt pred ACK).

    uint32_t 	ulTxDataLen;		// Celkova cistych delka odesilanych dat.
    uint8_t 	*pucTxData = NULL;	// Pointer na odesilana data (uziv. aplikace musi data drzet v pameti, nemuzu si tvorit jejich kopii u velkych dat).

    uint8_t		pucRxData[DATA_RX_SIZE_BUFF];	// Velikost prijimaciho bufferu na cista (!) data.
    uint32_t	ulRxDataCntr;		// Citac pro zaplneni prijimaciho bufferu pucRxData.

    uint8_t		*pucRxDataWork = NULL, *pucRxDataBackUp = NULL, *pucRxDataA = NULL, *pucRxDataB = NULL;	// Pomocne pointery na hlavni DATA RxBuffer.
    uint32_t	ulRxBuffSize;		// Aktualni delka hlavniho DATA RxBufferu (= celkova kapacita bufferu, ne obsazenost).
    uint8_t		uc_demaged_cntr;	// Pocitadlo pro znovu vyslani porusenho pcktu.


    uint8_t		ucBinActive;		// Flag, jestli prenasim nebo neprenasim binarku.
    DataTypes 	eType;				// Typ dat
    uint32_t	ulBinOffset;
}DataStructTypeDef;




int16_t 	get_pckt_dest_id(const volatile BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_src_id(const volatile BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_length(const volatile BasePcktUnionTypeDef * pPckt);
int16_t 	get_pckt_cntr(const volatile BasePcktUnionTypeDef * pPckt);
DataTypes 	get_data_type(const volatile BasePcktUnionTypeDef * pPckt);
uint16_t 	get_pckt_cnt_all(const volatile BasePcktUnionTypeDef * pPckt);
uint16_t 	get_pckt_cnt_all(const uint16_t ulLength);
uint8_t 	calc_crc(const volatile uint8_t* pucData, const uint16_t ucLength);
uint8_t 	calc_crc(const volatile BasePcktUnionTypeDef * pPckt);
uint8_t 	is_crc_valid(const volatile BasePcktUnionTypeDef * pPckt);

int16_t 	validate_ack_pckt(const volatile BasePcktUnionTypeDef * pPckt, uint16_t uiExpectedCntr) ;
int16_t 	get_ackt_pckt_num(const volatile BasePcktUnionTypeDef * pPckt, uint16_t usExpectedShortId);
int16_t 	get_ackt_pckt_num_pure(const volatile BasePcktUnionTypeDef * pPckt);
void 		create_data_pckt(BasePcktUnionTypeDef * sPckt, int16_t uiDestID, int16_t uiSrcID, const uint8_t* pucData, uint16_t uiDataLen, uint32_t uiPcktCntr, DataTypes ucType);
void 		create_ack_pckt(BasePcktUnionTypeDef * sPckt, int16_t uiDestID, int16_t uiSrcID, uint32_t uiRxExpectedPcktNum, DataTypes ucType);



template <class T>
class ProtocolBase {
	protected:

		ItfStructTypeDef		sItf;


		// GEN 2:
		T 							*_bus = NULL;
		TransactionStructTypeDef 	*_transaction_struct = NULL;


#if defined(TARGET_BYZANCE_YODAG2)
		ExtMem 				*_extmem;
#endif

		// IO_BASE_LVL(DigitalOut 			*iobaselvl;)
		// IO_BASE_LVL(DigitalOut 			*iotxactiv;)
		// IO_BASE_LVL(DigitalOut 			*iosenddata;)
		// IO_CLEAN(DigitalOut 				*ioclean;)



	public:
		// Konstruktor tridy
		ProtocolBase(int16_t * my_short_id){
			_transaction_struct									= new TransactionStructTypeDef;
			_transaction_struct->pckt_buff_working				= &_transaction_struct->pckt_buff_array[0];
			_transaction_struct->wait_for_ack					= false;
			_transaction_struct->state 							= BASE_STATE_READY;
			_transaction_struct->tx_data.last_valid_pckt_num	= -1;
			_transaction_struct->rx_last_data_pckt_num			= -1;
			_transaction_struct->rx_data_work					= &_transaction_struct->rx_data[0];
			_transaction_struct->rx_data[0].picked_up			= true;	// Buffery na cista data jsou po startu prazdne.
			_transaction_struct->rx_data[1].picked_up			= true;	// Buffery na cista data jsou po startu prazdne.


			sItf.psMyShortID = my_short_id;								// Prirazeni meho vlastniho Short ID.
			srand(get_chip_seed());										// Seed pro generator random cisel.

			/*
			sData.uiTxPcktCntr = 0;
			sData.ulRxDataCntr = 0;
			sData.uiTxSubCntr = 0;
			sData.pucRxDataBackUp = sData.pucRxDataWork;
			sData.pucRxDataWork = sData.pucRxData;		// Standartni buffer.
			sData.ulRxBuffSize = DATA_RX_SIZE_BUFF;
			sData.uc_demaged_cntr = 0;
			sItf.ucRxFlag = false;
			sData.lLastValidAckNum = -1;	// Nutne zaporne (test if -1 < 0).

			_bus->template ucTxActive = 0;
			_bus->template sPckt.ucWaitForAck = 0;
			_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;
			_bus->template sPckt.usRxAckEveryCntr = 0;
			_bus->template sPckt.usTxAckEveryCntr = 0;
			_bus->template sPckt.ucRepeatTransfer = 0;


			// Vychozi buffer, se kterym pracuje SerialPckt/WrlsPkct
			_bus->template sPckt.NewBuffPtrISR = &_bus->template sPckt.NewBuff[0];

			sData.ulBinOffset = 0;
			sData.uc_demaged_cntr = 0;

			sData.pucTxData = NULL;
			sData.ulTxDataLen = 0;
			sItf.usShortIdTx = 0;
			sData.eType = TYPE_ERROR_STATE;
			sData.ucBinActive = 0;

			sBin.uiBinTotalSize = 0;
			sBin.uiBlockCntr = 0;
			sBin.uiBlockTotalCnt = 0;;


			_ready = true;	// Pripraveno na odesilani dat.
			IO_CLEAN(ioclean = new DigitalOut(X03, 0);)	// Debug pin
			IO_BASE_LVL(iotxactiv = new DigitalOut(X03, 0);)    // Debug pin
			IO_BASE_LVL(iosenddata = new DigitalOut(X02, 0);)    // Debug pin
			*/
		};


		/**
		 * Napojeni na HW rozhrani pro prijem/odesilani pcktu.
		 */
		void attach_bus(T *bus){
			if(bus == NULL){
				BUSDBG("[Base] attach_bus: NULL\n");
			}
			_bus = bus;
			_bus->template get_timeout()->save_last_received_time();	// Aktualizace casu.
		}


		/**
		 * Vraci pointer na buffer pcktu, kam ma HW rozhrani sypat prijate pckty.
		 */
		ProtocolBasePcktBuff * get_working_buff(void){
			return _transaction_struct->pckt_buff_working;
		}

		/**
		 * Hlavni stavova masina low lvl vrstvy protokolu.
		 */
		void inline state_machine(void){
			state_machine_rx_new();
			state_machine_tx_new();
		}


		/**
		 * Je protokol pripraven k odesilani dat?
		 */
		bool is_ready(void){
			return _ready;
		}

	    /**
	     * Prenasim aktualne binarku?
	     */
	    bool is_bin_active(void){
	    	return (sData.ucBinActive == 1) ? true : false;
	    }

		void set_ready(bool ready){
			_ready = ready;
		}

		/**
		 * Getter na pointer s prijatymi daty.
		 */
		uint8_t * get_rx_data(void){
			/*PROT_PLUS("BASE:\n");
			for(uint8_t i = 0; i < 4; i++){
				PROT_PLUS("0x%02X, ", sItf.pucRxData[i]);
			}
			PROT_PLUS("\n\n");*/

			return sItf.pucRxData;
		}

		/**
		 * Getter na delku prijatych dat.
		 */
		uint32_t get_rx_data_len(void){
			return sItf.ulRxDataLen;
		}

		/**
		 * Getter na Flag rikajici, ze jsou pripravena data k vyzvednuti.
		 */
		bool get_rx_flag(void){
			return sItf.ucRxFlag;
		}

		/**
		 * Vymazaze flag indikujici nove prijata data. Teprve po smazani protokol pripravi dalsi data k vyzvednuti.
		 */
		void clear_rx_flag(void){
			sItf.ucRxFlag = false;
		}

		/**
		 * Getter na Short ID odesilatele dat.
		 */
		uint16_t get_src_id(void){
			return sItf.usSrcID;
		}

		int16_t * get_my_short_id(void){
			return sItf.psMyShortID;
		}

		int get_timeout_ms(void){
			//return _tout->read_ms();
			return 0;
		}


#ifdef PRTCLDBG_FW
		void create_dummy_data_loc(uint8_t* puc_data, uint16_t ui_len) {
			for (uint16_t j = 0; j < ui_len; j++) {
				puc_data[j] = (uint8_t) ('A') + j % 26;
			}
		}
#endif

		/**
		 * Zajisti odeslani binarky ulozene v externi FLASH pameti Yody do device.
		 * Staci zavolat a fce se o cele postara.
		 *
		 * @param uiLength		Delka binarky v Bytech.
		 * @param usShortID		Short ID device kam ma byt binarka dorucena.
		 */
		/*
#if defined(TARGET_BYZANCE_YODAG2)
		uint8_t send_bin(uint32_t bin_len, int16_t dest_short_id, DataTypes binary_type){
			if(!((binary_type == TYPE_BINARY_FIRMWARE) || (binary_type == TYPE_BINARY_BOOT))){
				BUSDBG("Nevalidny datovy typ pri prenosu binarky.\n");
				return 2;
			}

#ifdef PRTCLDBG_FW
			static uint8_t test_data[2500];

			create_dummy_data_loc(test_data, 2500);
			BUSDBG("Dummy generated.\n");

			_extmem->write_data(EXTPART_BINARY, 0, test_data, 2500);
			wait_ms(50);
			BUSDBG("Dummy wrote %c, %c, %c, %c, %c.\n",test_data[0], test_data[1], test_data[2], test_data[3], test_data[4]);
#endif

			// Nactu prvni blok binarky z externi flashky, dalsi bloky si sam nacita Tx statemachine protokolu.
			_extmem->read_data(EXTPART_BINARY, 0, sBin.pucBin, BIN_BLOCK_SIZE);

#ifdef PRTCLDBG_FW
			BUSDBG("Uvodni nacteni dat (%dB):\n", BIN_BLOCK_SIZE);
			for(uint32_t i = 0; i < BIN_BLOCK_SIZE; i++){
				BUSDBG("%c,", sBin.pucBin[i]);
			}
			BUSDBG("\n");
#endif
			sBin.uiBinTotalSize = bin_len;
			sBin.uiBlockCntr = 1;

			// Spocitam si, kolik bloku celkem budu z flashky vycitat (kolikrat udelam flash read)
			sBin.uiBlockTotalCnt = sBin.uiBinTotalSize/BIN_BLOCK_SIZE;
			if((sBin.uiBlockTotalCnt * BIN_BLOCK_SIZE) < sBin.uiBinTotalSize){
				sBin.uiBlockTotalCnt++; //Prictu jeden blok , ktery neni cely zaplneny.
			}

			// Predam prvni cast dat a celkovou (!) delku dat.
			send_data(sBin.pucBin, sBin.uiBinTotalSize, dest_short_id, binary_type, 1);
			return 0;
		}
#endif
*/

		/**
		 * Funkce pro odeslani dat, staci zavolat a ona se cela postara.
		 * Teno prikaz je zcela ignorovan, pokud neni dokoncena predchozi odesilaci udalost.
		 *
		 * @param pucDataLoc Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
		 * @param uiLength Delka odesilanych dat.
		 * @param usTargetShortID Adresa, kam maji byt data dorucena.
		 */
		/*uint8_t send_data(uint8_t * data, uint32_t data_len, int16_t dest_short_id, DataTypes data_type = TYPE_USER_DATA, uint8_t send_bin = 0) {
			//BUSDBG("[Protocol: SendData] len=%dB, dest_short_id=0x%04X, _ready=%d\n", data_len, dest_short_id, _ready);
			BUSDBG("[Protocol: send_data enterer..\n");

			// Debug:
			for (uint8_t var = 0;  var < 2; var++) {
				IO_BASE_LVL(iotxactiv->write(1);)
				IO_BASE_LVL(iotxactiv->write(0);)
			}
			IO_BASE_LVL(iosenddata->write(1);)


			// Je prenosova cesta pripravena k dalsimu odesilani?
			if(_ready == false){
				IO_BASE_LVL(iosenddata->write(0);)
				BUSDBG("[Protocol: send_data return 1..\n");
				return 1;	// Neni, dam o to mvedet vyse.
			}
			_ready = false;	// Byla pripravena, ale timto odeslanim uz neni.

			// Kontrola validity dat + TODO duplicitni kontrola ucTxActive == 0 ???
			if (!((_bus->template ucTxActive == 0) && (data_len != 0) && (data != NULL))){
				_ready = true;
				BUSDBG("[Protocol: send_data return 2\n");
				return 2;
			}


			if((data_type == TYPE_BINARY_FIRMWARE) || (data_type == TYPE_BINARY_BOOT)){
				memcpy(&pucMessageData, data, BIN_BLOCK_SIZE);	// Udelam si kopii dat.
			}else{
				memcpy(&pucMessageData, data, data_len);	// Udelam si kopii dat.
			}


			_bus->template ucTxActive = 1;

			_tout->lLastAck = (int32_t)_tout->read_ms();

			_bus->template sPckt.ucWaitForAck = 0;
			_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;
			_bus->template sPckt.usRxAckEveryCntr = 0;
			_bus->template sPckt.usTxAckEveryCntr = 0;


			// ISR maka s buff 1, tak ja zde pracuju s 0 (a naopak)
			if(_bus->template sPckt.NewBuffPtrISR == &_bus->template sPckt.NewBuff[0]) {
				_bus->template sPckt.NewBuffPtrISR =  &_bus->template sPckt.NewBuff[1];
			}else{
				_bus->template sPckt.NewBuffPtrISR =  &_bus->template sPckt.NewBuff[0];
			}

			sData.uiTxPcktCntr = 0;
			sData.uiTxPcktCntAll = get_pckt_cnt_all(data_len);
			sData.ulRxDataCntr = 0;
			sData.lLastValidAckNum = -1;
			sData.ulBinOffset = 0;		// Nula, aby pri odesilani beznych dat (ne binarky) byla spravne posunuta adresa.
			sData.uiTxAttemptCntr = 0;
			_repeat_transfer = 0;

			// Prevezmu pozadavky do interni struktury.
			sData.pucTxData = pucMessageData;
			sData.ulTxDataLen = data_len;
			sItf.usShortIdTx = dest_short_id;
			sData.eType = data_type;
			sData.ucBinActive = send_bin;

			BUSDBG("[Protocol: send_data return 0\n");
			return 0;
		}*/


		/**
		 * Vycisti prijimaci buffery protokolu. Cistka vcetne low lvl pcktu, tj.
		 * od teto chvilu bude prichozi byte prvnim bytem pcktu a take jsou smazany uz prijate pckty.
		 */
		void clear_rx_pckt_buff(void){
			IO_CLEAN(ioclean->write(1);)
			/*_bus->template sPckt.usRxAckEveryCntr = 0;	// Posunu citac bufferu na zacatek.
			_bus->template clear_isr_buffer();
			_bus->template sPckt.NewBuff[0].clear();
			_bus->template sPckt.NewBuff[1].clear();*/
			IO_CLEAN(ioclean->write(0);)
		}



		// Hlavni callback (pro filtrovani systemovych a uziv. callbacku)
		template<typename Tloc>
		void attach_core_callback_rx_finished(Tloc *object, void (Tloc::*member)(DataTypes, int16_t)) {
			sItf.core_callback_rx_finished.attach(object, member);
		}
		template<typename Tloc>
		void attach_core_callback_tx_finished(Tloc *object, void (Tloc::*member)(DataTypes)) {
			sItf.core_callback_tx_finished.attach(object, member);
		}
		template<typename Tloc>
		void attach_core_callback_rx_long_data(Tloc *object, void (Tloc::*member)(DataTypes, int32_t)) {
			sItf.core_callback_rx_long_data.attach(object, member);
		}
		template<typename Tloc>
		void attach_core_callback_rx_long_part(Tloc *object, void (Tloc::*member)(DataTypes)) {
			sItf.core_callback_rx_long_part.attach(object, member);
		}
		template<typename Tloc>
		void attach_core_callback_overflow(Tloc *object, void (Tloc::*member)(void)) {
			sItf.core_callback_overflow.attach(object, member);
		}
		template<typename Tloc>
		void attach_core_callback_tx_failed(Tloc *object, void (Tloc::*member)(DataTypes, bool, int16_t)) {
			sItf.core_callback_tx_failed.attach(object, member);
		}



		/**
		 * Navaze do protokolu Short ID daneho zarizeni a s timto ID odesilani pckty.
		 *
		 * @param *ps_short_id 	Pointer na Short ID
		 */
		void attach_my_short_id(int16_t * ps_short_id){
			sItf.psMyShortID = ps_short_id;
		}


		/**
		 * Navaze do protokolu referenci na externi pamet. Vyuziti pro pro prime nacitani binarky z flash pameti.
		 *
		 * @param **extmem 	Pointer na pointer na objekt externí paměti.
		 */
#if defined(TARGET_BYZANCE_YODAG2)
		void attach_ext_mem(ExtMem *extmem){
			_extmem = extmem;
		}
#endif


		uint32_t get_tx_bin_progress(void){
			//ByzanceLogger::info("uiBlockCntr=%d, uiBlockTotalCnt=%d\n", sBin.uiBlockCntr, sBin.uiBlockTotalCnt);
			return ((100*sBin.uiBlockCntr) / sBin.uiBlockTotalCnt);
		}




		uint8_t send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id){
			// Je base vrstva pripravena vysilat? Ne, prave vysila a nebo prijma.
			if(_transaction_struct->state != BASE_STATE_READY){
				return 1;
			}

			// Ma volno i HW rozhrani? Tj. po urcitou dobu neprisla zadna data
			if (_bus->template get_timeout()->expired_get_last_received_time(TIMEOUT_BUS_IDLE) == false){
				return 2;
			}
			// Pockam nahodny cas.
			Thread::wait(rand() % 20);

			// Znovu kouknu, jestli je HW volny.
			if (_bus->template get_timeout()->expired_get_last_received_time(TIMEOUT_BUS_IDLE) == false){
				return 3;
			}


			// Splneny podminky volnosti sbernici, udelam si kopii dat a zahaim vysilani.
			memcpy(_transaction_struct->tx_data.data, data, data_len);
			_transaction_struct->tx_data.data_len = data_len;
			_transaction_struct->tx_data.dst_short_id = dest_short_id;
			_transaction_struct->tx_data.last_valid_pckt_num = -1;

			_transaction_struct->tx_data.pckt_repeat_cntr = 0;

			_transaction_struct->wait_for_ack = false;							// Nez vyslu prvni pckt, necekam na ACK.
			_bus->template get_timeout()->save_my_last_received_ack_time();		// Zacnu odted merit cas.
			_transaction_struct->state = BASE_STATE_BUSY_TX;					// Jsem ve stavu vysilani.

			return 0;
		}





	private:
		uint32_t 			ulPom, ulPcktCnt;		// Pomocne promenne.
		DataStructTypeDef 	sData;					// Struktura pro popi cely odesilanych dat.
		BinStructTypeDef	sBin;					// Data pro rizeni odesilani binarky.
		uint8_t 			pucMessageData[MQTT_MAX_PACKET_SIZE];		// Buffer pro odesilanou zpravu pres protokol
		bool				_ready;
		uint8_t				_repeat_transfer;		// Pocitadlo pro opakovani celeho prenosu v pripade chyby.




		/**
		 * Nastavi na jeden ze dvou bufferu pro cista prijimana data.
		 */
		void set_rx_data_buff(uint8_t i){
			switch(i){
				case 0:
					_transaction_struct->rx_data_work 				= &_transaction_struct->rx_data[0];
					break;

				case 1:
					_transaction_struct->rx_data_work 				= &_transaction_struct->rx_data[1];
					break;
				default:
					BUSDBG("[RX]set_rx_data_buff - invalid = %d.\n\n", i);
			}
		}

		/**
		 * Aktualne pouzivana struktura.
		 */
		uint8_t get_rx_data_buff_activ(void){
			if(_transaction_struct->rx_data_work == &_transaction_struct->rx_data[0]){
				return 0;
			}else if(_transaction_struct->rx_data_work == &_transaction_struct->rx_data[1]){
				return 1;
			}else{
				BUSDBG("[RX]get_rx_data_buff - ERROR.\n\n");
				return 255;
			}
		}




		// Prohodi oba datove buffery
		void switch_rx_data_buff(void){
			if(get_rx_data_buff_activ() == 0){
				set_rx_data_buff(1);
			}else{
				set_rx_data_buff(0);
			}
		}

		void clear_rx_data_buff_work(void){
			_transaction_struct->rx_data_work->data_buff_filled = 0;
			_transaction_struct->rx_data_work->picked_up = true;
			_transaction_struct->rx_last_data_pckt_num = -1;
		}


		/**
		 * Prepise datovou cast packetu do Rx bufferu. Ktery buffer to je je dano hodnotou ve 'work' pointerech.
		 */
		void pick_up_pure_data(const volatile BasePcktUnionTypeDef * pPckt, uint16_t real_data_len){
			if(_transaction_struct->rx_data_work == NULL){
				BUSDBG_ALL("work=NULL\n");
			}
			if(pPckt == NULL){
				BUSDBG_ALL("pckt=NULL\n");
			}
			/*BUSDBG_ALL("pckt_data_len=%d\n", pPckt->pckt.bDataLen);

			BUSDBG_ALL("Inside: filled=%d\n", _transaction_struct->rx_data_work->data_buff_filled);
			BUSDBG_ALL("Inside: real_data_len=%d\n", real_data_len);
			BUSDBG_ALL("Inside: data=%c, %c\n", pPckt->pckt.pucData[0], pPckt->pckt.pucData[1]);*/

			BUSDBG_ALL("rx_work=0x%08X,    ", _transaction_struct->rx_data_work);
			BUSDBG_ALL("rx_0=0x%08X,     ", &_transaction_struct->rx_data[0]);
			BUSDBG_ALL("rx_1=0x%08X\n", &_transaction_struct->rx_data[1]);


			memcpy((void *)&_transaction_struct->rx_data_work->data[_transaction_struct->rx_data_work->data_buff_filled], (const void*)pPckt->pckt.pucData, real_data_len); // Prekopiruju cista data.
		    _transaction_struct->rx_data_work->data_buff_filled += real_data_len;	// Inkrementuju si citac v Rx bufferu dat.
		}


		/**********************************************************
		 *   ____  __  __
		 *	|  _ \ \ \/ /
		 *	| |_) | \  /		NEW			NEW			NEW
		 *	|  _ <  /  \		NEW			NEW			NEW
		 *	|_| \_\/_/\_\
		 *
		 * Rx state machine proces pro obsluhu funkci uartu.
		 **********************************************************/
		void inline state_machine_rx_new(void){
			ProtocolBasePcktBuff	*loc_rx_pckt_buff;
			BasePcktUnionTypeDef	loc_tx_pckt, *loc_rx_pckt;


			// Pockam si, az HW rozhrani dokonci zapis jednoho pcktu.
			uint8_t i = 0;
			while(_transaction_struct->pckt_buff_working->is_busy() == true){
				if(i > 50){
					BUSDBG_ALL("Uvaznuti 1.\n\n\n");
				}
				i++;
			}

			// ISR maka s buff 0, tak ja zde pracuju s 1 (a naopak)
			if(_transaction_struct->pckt_buff_working == &_transaction_struct->pckt_buff_array[0]) {
				loc_rx_pckt_buff = &_transaction_struct->pckt_buff_array[1];
			}else{
				loc_rx_pckt_buff = &_transaction_struct->pckt_buff_array[0];
			}


			/* //Kontrola, jestli se mi pckt buffery spravne prehazuji.
			BUSDBG_ALL("pckt_buff_work=0x%08X,    ", _transaction_struct->pckt_buff_working);
			BUSDBG_ALL("pckt_buff_0=0x%08X,     ", &_transaction_struct->pckt_buff_array[0]);
			BUSDBG_ALL("pckt_buff_1=0x%08X\n", &_transaction_struct->pckt_buff_array[1]);*/



			// ###########################################################################
			// ### Projedu si vsechny Rx packety (je jich <= N).
			// ###########################################################################
			for(uint8_t i = 0; i < loc_rx_pckt_buff->get_used_cnt() ;i++){
				BUSDBG("-------\n[RX] Zpracovavam pckt #%d/%d:\n", i, loc_rx_pckt_buff->get_used_cnt());

				// Vezmu si pointer na zpracovavany pckt.
				loc_rx_pckt = loc_rx_pckt_buff->get(i);

				// Zkontroluji platnost CRC
				if(is_crc_valid(loc_rx_pckt) == 0){
					BUSDBG("[RX] Poruseny pckt, continue\n");
					continue;	// Tento je vadny, pokracuju dalsim.
				}

				BUSDBG("[RX] PCKT: SrcID=0x%04X, DestID=0x%04X, myShortID=0x%04X, PcktCntr=%03d\n", loc_rx_pckt->pckt.bSrcID, loc_rx_pckt->pckt.bDestID, *sItf.psMyShortID, get_pckt_cntr(loc_rx_pckt));


				// Kontrola, jestli DestinationID v pcktu odpovida memu ID. Pokud neodpovida, pckt neni pro me.
				if(get_pckt_dest_id(loc_rx_pckt) != *sItf.psMyShortID){
					BUSDBG("[RX] myID=0x%04X, DestID=0x%04X - tento data pckt neni muj (waitForAck=%d).\n", *sItf.psMyShortID, get_pckt_dest_id(loc_rx_pckt), _transaction_struct->wait_for_ack);

					//_transaction_struct->wait_for_ack = false;	// Data nebyla pro me, zahazuju je a necakam na ACK.
					continue;
				}

				//////////////////////////////////////////////////////////////////////////////////////////////
				// Jsem v rezimu Tx? (tzn. tato instance vysila data a prijima ACK) Zpracovavam prichozi ACK.
				//////////////////////////////////////////////////////////////////////////////////////////////
				if(_transaction_struct->state == BASE_STATE_BUSY_TX){
					BUSDBG("[RX] BASE_STATE_BUSY_TX.\n");
					int16_t pom = get_ackt_pckt_num_pure(loc_rx_pckt);

					// Je to ACK pckt? Ano..
					if(pom >= 0){
						BUSDBG("[RX] Je to ACK #%d.\n", pom);

						if(_transaction_struct->wait_for_ack == true){
							BUSDBG("[RX]Zpracuju ACK.\n")
							_transaction_struct->tx_data.last_valid_pckt_num = pom;


							// Byl to posledni pckt?
							if(_transaction_struct->tx_data.last_valid_pckt_num == (get_pckt_cnt_all(_transaction_struct->tx_data.data_len) - 1)){
								BUSDBG("[RX] Toto byl posledni pckt: callback tx_finished.\n");
								_transaction_struct->state = BASE_STATE_READY;	// Prechazim do klidoveho stavu.
								// TODO zavolat callback tx_finished
								continue;
							}

							_bus->template get_timeout()->save_my_last_received_ack_time();	// Ulozim cas posledniho prijmu MEHO ACK pcktu.
							_transaction_struct->wait_for_ack = false;
							continue;
						}else{
							BUSDBG("[RX] ACK jsem necekal, zahodim ho.\n");
							continue;
						}
					}else{
						BUSDBG("[RX] Jsou to data.\n");
						continue;	// Kdyz vysilam, jedine co prijimam jsou ACK packety. Ostatni je bordel.
					}
				}


				//////////////////////////////////////////////////////////////////////////////////////////////
				// Jsem v rezimu prijmu nebo mam dokonce volno?
				//////////////////////////////////////////////////////////////////////////////////////////////
				if((_transaction_struct->state == BASE_STATE_BUSY_RX) || (_transaction_struct->state == BASE_STATE_READY)){
					BUSDBG("[RX] BASE_STATE_BUSY_RX.\n");

					// Uz jsem ve stavu, ze prijmam a proto beru jen pckty se zajimavym SRC ID.
					if((_transaction_struct->state == BASE_STATE_BUSY_RX) && (_transaction_struct->rx_data_work->src_short_id != get_pckt_src_id(loc_rx_pckt))){
						BUSDBG("[RX] Neplatne SRC ID, get=0x%04X, ocekavano=0x%04X.\n", get_pckt_src_id(loc_rx_pckt), _transaction_struct->rx_data_work->src_short_id);
						continue;
					}


					// Jsem ready a je toto PRVNI packet? Pak zahajim prijem.
					int16_t iPom = get_pckt_cntr(loc_rx_pckt);
					if((_transaction_struct->state == BASE_STATE_READY) && (iPom == 0)){
						BUSDBG("[RX] Toto byl PRVNI pckt (pickedup=%d, time=%d).\n", _transaction_struct->rx_data_work->picked_up, _transaction_struct->rx_data_work->time);
						_transaction_struct->state = BASE_STATE_BUSY_RX;	// Nastavim si status.

						// Zde makam uz s prohozenym bufferem a ten by mel byt prazdny (jiz vyzvednuty), kontrola.
						if (_transaction_struct->rx_data_work->picked_up == false){
							// todo overflow - buffer nebyl vyzvednuty
							BUSDBG_ALL("[RX] Working buffer overflow.\n");
						}

						// Procistim si buffer pred pouzitim.
						clear_rx_data_buff_work();

						// Ulozim si s kym jsem zacal komunikovat.
						_transaction_struct->rx_data_work->src_short_id = get_pckt_src_id(loc_rx_pckt);
					}

					_bus->template get_timeout()->save_my_last_received_data_time();	// Ulozim cas posledniho prijmu MEHO data pcktu.

					// Overim, jestli prijmam ocekavany pckt (tzn. mam prijmuto 0 az 5 a ted cekam 6, nemuzu prijmout 7, 8, atp.)
					if(!((iPom == (_transaction_struct->rx_last_data_pckt_num + 1)))){
						BUSDBG("[RX] Received DATA - ZAHAZUJI (cekam %d, dostal jsem %d).\n", _transaction_struct->rx_last_data_pckt_num  + 1, iPom);

						// Pckty s nizsim cislem (starsi) potvrdim, aby mi odesilatel poslal dalsi. U ostatnich mlcim a odesilatel mi pak posle starsi pckt.
						if((_transaction_struct->rx_last_data_pckt_num + 1) > iPom){
							BUSDBG("[RX] Posilam vyrovnavaci ACK #%d.\n", iPom);
							create_ack_pckt(&loc_tx_pckt, _transaction_struct->rx_data_work->src_short_id, *(sItf.psMyShortID), (uint32_t)iPom, TYPE_USER_DATA);
							_bus->template send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL);
						}else{
							BUSDBG("[RX] Prilis novy ACK #%d. FIXME vysilac se ma vratit zpet kdyz nedojde ACK\n", iPom);
						}
						continue;
					}
					BUSDBG("[RX] Received DATA pck num %d\n", iPom);

					// Vsechno v pohode, ulozim si cislo pcktu.
					_transaction_struct->rx_last_data_pckt_num = iPom;

					// Poslu ACK.
					create_ack_pckt(&loc_tx_pckt, _transaction_struct->rx_data_work->src_short_id, *(sItf.psMyShortID), (uint32_t)_transaction_struct->rx_last_data_pckt_num, TYPE_USER_DATA);
					_bus->template send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL);


					// Je aktualne prijaty packet ten POSLEDNI z celych dat? Ano, je posledni.. (-1 ptz pckty cisluju od 0 a v pcktu je jejich pocet)
					bool last_pckt = _transaction_struct->rx_last_data_pckt_num == (get_pckt_cnt_all(loc_rx_pckt) - 1);
					int16_t data_part_len;
					BUSDBG("[RX] Posledni pckt=#%d (N=%d)\n", last_pckt, get_pckt_cnt_all(loc_rx_pckt));
					if(last_pckt){
						BUSDBG("[RX] pckt_len=%d\n", get_pckt_length(loc_rx_pckt));
						BUSDBG("[RX] pckt_cnt_all=%d\n", get_pckt_cnt_all(loc_rx_pckt));
						BUSDBG("[RX] za_minusem=%d\n", (get_pckt_cnt_all(loc_rx_pckt) - 1)*PCKT_SIZE_DATA);

						data_part_len = get_pckt_length(loc_rx_pckt) - (get_pckt_cnt_all(loc_rx_pckt) - 1)*PCKT_SIZE_DATA; // Spocitam si, kolik bytu v poslednim packetu je opravdu datovych.
					}else{
						data_part_len = PCKT_SIZE_DATA;	// Datovy packet je plne obsazeny.
					}

					// Vyzvednu si cista data z packetu a ulozim.
					BUSDBG("[RX] Data picked up (%dBytes).\n", data_part_len);
					pick_up_pure_data(loc_rx_pckt, data_part_len);
					BUSDBG("[RX] Data picked up - OUT.\n");

					// Pro posledni pckt ukoncim celou transakci.
					if(last_pckt){
						BUSDBG("[RX] Koncim transakci - rx_finished_callback.\n\n");

						// Doplnim o ukoncujici informace.
						_transaction_struct->rx_data_work->picked_up = false;	// Data nebyla jeste vyzvednuta.
						_transaction_struct->rx_data_work->time = _bus->template get_timeout()->read_ms();

						switch_rx_data_buff();								// Prohodim buffery, pristi prijem je do druheho bufferu.
						_transaction_struct->state = BASE_STATE_READY;		// Prechazim do klidoveho stavu.
						_transaction_struct->rx_last_data_pckt_num	= -1;	// Reinit na vychozi hodnotu.

						//todo callback rx transakce finished
						continue;
					}
				}
			}	// end for loop



			// Smazu obsah aktualne zpracovaneho packet bufferu.
			loc_rx_pckt_buff->clear();


			// Pockam si, az HW rozhrani dokonci zapis jednoho pcktu.
			i = 0;
			while(_transaction_struct->pckt_buff_working->is_busy() == true){
				if(i > 50){
					BUSDBG_ALL("Uvaznuti 2.\n\n\n");
				}
				i++;
			}
			// ISR maka s buff 0, tak ja zde pracuju s 1 (a naopak)
			if(_transaction_struct->pckt_buff_working == &_transaction_struct->pckt_buff_array[0]) {
				_transaction_struct->pckt_buff_working = &_transaction_struct->pckt_buff_array[1];
			}else{
				_transaction_struct->pckt_buff_working = &_transaction_struct->pckt_buff_array[0];
			}
		}






		/**********************************************************
		 *
		 * ########    ##  ##
		 *    ##        ####	NEW			NEW			NEW
		 *    ##         ##		NEW			NEW			NEW
		 *    ##        ####
		 *    ##       ##  ##
		 *
		 * State machine - odesilani packetu z MCU
		 **********************************************************/
		void inline state_machine_tx_new(void){
			BasePcktUnionTypeDef		loc_tx_pckt;
			bool						timeout;


			if(_transaction_struct->state == BASE_STATE_BUSY_TX){
				// Zkontroluju timeout
				timeout = _bus->template get_timeout()->expired_my_last_received_ack_time(TIMEOUT_TX_REPEAT_DELAY);

				// Pokud cekam na ACK, neodesilam dalsi pckty.
				if((_transaction_struct->wait_for_ack)){
					// Timeout nevyprsel, tak vyskocim. Jinak budu posilat pckt znovu.
					if((timeout == false)){
						return;		// Vyskakuju z funkce.
					}


					// Muzu zkusit jeste znovu vyslat pckt, na ktery mi nedoslo ACK?
					if(_transaction_struct->tx_data.pckt_repeat_cntr < TIMEOUT_ATTEMPT_CNT){
						// S danou konstantou budu opakovat vysilani PCKTu
						timeout = _bus->template get_timeout()->expired_my_last_received_ack_time(TIMEOUT_TX_REPEAT_DELAY + _transaction_struct->tx_data.pckt_repeat_cntr * TIMEOUT_TX_REPEAT_PERIOD);

						// Jeste nenadesel cas zopakovat vyslani.
						if(timeout == false){
							return;		// Vyskakuju z funkce.
						}else{
							BUSDBG("[TX] Zopakuj vysilani pcktu.\n");

							// Zvysim pocet opakovani a dole znovu vyslu.
							_transaction_struct->tx_data.pckt_repeat_cntr++;
						}
					}else{
						BUSDBG("[TX] todo tx_failed callback.\n");
						_transaction_struct->state = BASE_STATE_READY;	// Prechazim do klidoveho stavu.
						// todo tx_failed callback
						return;		// Vyskakuju z funkce.
					}
				}

				// Vytvorim dalsi pckt a poslu ho.
				create_data_pckt(&loc_tx_pckt, _transaction_struct->tx_data.dst_short_id, *(sItf.psMyShortID), &_transaction_struct->tx_data.data[(_transaction_struct->tx_data.last_valid_pckt_num + 1) * PCKT_SIZE_DATA], _transaction_struct->tx_data.data_len, _transaction_struct->tx_data.last_valid_pckt_num + 1, TYPE_USER_DATA);
				_bus->template	send_pckt(loc_tx_pckt.all, PCKT_SIZE_ALL);
				_transaction_struct->wait_for_ack = true;



			}


		}













	/*****************************************************************************************************************
	/*****************************************************************************************************************
	/*****************************************************************************************************************
	/*****************************************************************************************************************
	/**** DOLE STARE VECI
	/*****************************************************************************************************************
	/*****************************************************************************************************************
	/*****************************************************************************************************************
	/*****************************************************************************************************************





		/**
		 * Pri prijmu prvniho packetu rozhoduju, jestli se cela data vejdou do jednoho bufferu,
		 * nebo ejstli musim prijmat na casti.
		 * Tato funkce vyhodnoti delku packetu a podle toho nastavi buffery pro dany typ prijmu.
		 */
		/*void inline state_machine_rx_prepare_buffers(BasePcktUnionTypeDef *pomPckt){
			// Data se nevejdou do Rx bufferu, zacnu to resit.
			if(get_pckt_length(pomPckt) > DATA_RX_SIZE_BUFF){
				sData.pucRxDataA = &sData.pucRxData[0];		// Definuju si dilci buffery
				sData.pucRxDataB = &sData.pucRxData[DATA_RX_SIZE_BUFF/2]; // Definuju si dilci buffery
				sData.pucRxDataWork = sData.pucRxDataA;		// Pocatecni buffer je tento
				sData.ulRxBuffSize = DATA_RX_SIZE_BUFF/2;	// Pracovni kapacita bufferu.

				// Zavolam callback pro indikaci dlouhych dat.
				sItf.core_callback_rx_long_data.call(get_data_type(pomPckt), (int32_t) get_pckt_length(pomPckt));
			}else{
				sData.pucRxDataWork = sData.pucRxData;		// Standartni buffer.
				sData.pucRxDataA = NULL;					// Musi byt, kontroluju nize.
				sData.pucRxDataB = NULL;					// Musi byt, kontroluju nize.
				sData.ulRxBuffSize = DATA_RX_SIZE_BUFF;		// Pracovni kapacita bufferu.
			}
		}*/


		/**
		 * Pri zpracovani noveho packetu se divam, jestli se mi jeho datovou cast povede ulozit do rx bufferu.
		 * Zejmena pro dlouha data to znamena prepinat BuffA/BuffB a o beznych dat je zde kontrola na preteceni rxbufferu.
		 */
		/*void inline state_machine_rx_manage_buffers(void){
			// Jedu v rezimu dlouhych dat? Multibuffer podporu obslouzim.
			if(sData.pucRxDataA != NULL){
				// Predchozi data si uzivatal v Callbacku nevyzvedl? Pak dojde ke ztrate dat - data prepisu.
				if((sItf.ucRxFlag)){
					sItf.core_callback_overflow.call();
					BUSDBG("[RX] Multibuffer - Strop Rx bufferu.\n");

				}
				// Do ted pracuju s BuffA (sem jsem zapisoval data), presunu se na BuffB (z toho si data uzivatel cetl).
				if(sData.pucRxDataWork == sData.pucRxDataA){
					sData.pucRxDataWork = sData.pucRxDataB; 	// Presun pointeru na druhy buffer
					sItf.ulRxDataLen = sData.ulRxDataCntr; // Zverejnim pocet dat v puvodnim bufferu.
					sItf.pucRxData = sData.pucRxDataA;		// Zverejnim pointer na data.
					BUSDBG("[RX] Multibuffer - Switch to Buff B.\n");

				}else{
					sData.pucRxDataWork = sData.pucRxDataA; 	// Presun pointeru na druhy buffer
					sItf.ulRxDataLen = sData.ulRxDataCntr; // Zverejnim pocet dat v puvodnim bufferu.
					sItf.pucRxData = sData.pucRxDataB;		// Zverejnim pointer na data.
					BUSDBG("[RX] Multibuffer - Switch to Buff A.\n");
				}

				sData.ulRxDataCntr = 0;					// Vynuluju citac prac. bufferu.
				sItf.ucRxFlag = true;						// Info, ze jsou data neprectena.


				// Zavolam systemovy callback pro vyzvednuti dilcich dat.
				//sData.pfRxLongPartSystem_function_pointer.call(sData.eType);	// TODO kontrola nulovosti pointeru
				sItf.core_callback_rx_long_part(sData.eType);
			}else{ // Tato vetev by se nikdy nemela stat, ptz velka data jedou pres multi buffer a vsechno ostatni se musi do rx bufferu vejit
				sData.ulRxDataCntr = 0;	// zacnu zapisovat zad od zacatku (nesmi mi buffer nikdy pretect!).
				BUSDBG("[RX] Single - Strop Rx bufferu.\n");
			}
		}*/


		/**
		 * Prepise datovou cast packetu do Rx bufferu.
		 * Buffer je urcen pointerem pucRxDataWork, ktery je odlisny pro typ prenosu - kratka/dlouha data.
		 */
	/*	void inline state_machine_rx_save_pckt(BasePcktUnionTypeDef *pomPckt, uint32_t ulDataLen){
			memcpy((void *)&sData.pucRxDataWork[sData.ulRxDataCntr], (const void*)pomPckt->pckt.pucData, ulDataLen); // Prekopiruju cista data.
			sData.ulRxDataCntr += ulDataLen;	// Inkrementuju si citac v Rx bufferu dat.
		}*/


		/**
		 * Funkce volana po uspesnem prijmu posledniho packetu
		 */
	/*	void state_machine_rx_completed(uint8_t ucCall, int16_t sShortId, DataTypes eType){
			sData.pucRxDataWork[sData.ulRxDataCntr] = '\0';
			sItf.ulRxDataLen = sData.ulRxDataCntr; 		// Zverejnim pocet dat v puvodnim bufferu.
			sItf.pucRxData = sData.pucRxDataWork;		// Zverejnim pointer na data.
			sItf.usSrcID = sShortId;					// Predam Short ID odesilatele zpravy.
			sItf.ucRxFlag = true;							// Nastavim flag, uzivatel ho po vyzvednuti dat smaze.

			// Pripravim RX cast pro dalsi vymenu dat.
			_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;
			_bus->template sPckt.usTxAckEveryCntr = 0;

			sData.ulRxDataCntr = 0;
			sData.lLastValidAckNum = -1;
			sData.ulBinOffset = 0;
			sData.uiTxAttemptCntr = 0;

			_ready = true;	// Prijmuto vse, jsem ready.
			// BUSDBG("_ready y 4\n");

			// Zavolam callback
			if(ucCall == 1){
				//sData.pfRxFinishedSystem_function_pointer.call(sData.eType);	// TODO kontrola nulovosti pointeru
				sItf.core_callback_rx_finished(eType, sItf.usSrcID);
			}
		}
*/

		/**
		 * Funkce volana po uspesnem odeslani posledniho packetu
		 */
		/*void state_machine_tx_completed(uint8_t ucCall){
			// Pripravim TX cast pro dalsi vymenu dat.
			sData.uiTxPcktCntr = 0;
			sData.lLastValidAckNum  = -1;	// FIX na -1, v initu je taky -1 a ne 0;
			sData.uiTxAttemptCntr = 0;

			_bus->template sPckt.usRxAckEveryCntr = 0;
			_bus->template sPckt.usTxAckEveryCntr = 0;

			_bus->template ucTxActive = 0;
			_bus->template sPckt.uiRxIDLast = 0;
			_bus->template sPckt.ucWaitForAck = 1;
			BUSDBG("[RX] VSECHNY PCKT ODESLANY = ted prislo posledni ACK.\n");

			// Zavolam callback
			if(ucCall == 1){
				_ready = true;	// Doposilano, jsem ready.

				//sData.pfTxFinishedSystem_function_pointer.call(sData.eType);	// TODO kontrola nulovosti pointeru
				sItf.core_callback_tx_finished(sData.eType);
				BUSDBG("[RX] AckEvery=%d, ucTxActive=%d\n", _bus->template sPckt.usAckEveryN, _bus->template ucTxActive);
			}
		}
*/



		/**********************************************************
		 *   ____  __  __
		 *	|  _ \ \ \/ /
		 *	| |_) | \  /
		 *	|  _ <  /  \
		 *	|_| \_\/_/\_\
		 *
		 * Rx state machine proces pro obsluhu funkci uartu.
		 **********************************************************/
		/*void inline state_machine_rx(void){
			uint8_t 				ucTimeOut, ucSomeDataReceived = 0;
			int16_t 				iPom;
			ProtocolBasePcktBuff 	*p_pckt_buff_work;
			BasePcktUnionTypeDef	*p_pckt_work, pckt_tx;


			// Poresim timeout
			ucTimeOut = abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lRxTout)) > (int32_t)TIMEOUT_RX_CLEAR_BUFF;
			if(ucTimeOut != 0){
				_tout->lRxTout = _tout->read_ms();

				// Smazani packetoveho bufferu po delsi dobe necinnosti. Vymaze zbytky po kouscich dat, ktere netvori uceleny pckt.
				clear_rx_pckt_buff();
				// BUSDBG("[RX] TIME_OUT buffery procisteny.\n");
			}


			// Pockam si, az se v ISR dokonci zapis jednoho pcktu.
			while(_bus->template sPckt.NewBuffPtrISR->is_busy() == true);
			// ISR maka s buff 1, tak ja zde pracuju s 0 (a naopak)
			if(_bus->template sPckt.NewBuffPtrISR == &_bus->template sPckt.NewBuff[0]) {
				p_pckt_buff_work =  &_bus->template sPckt.NewBuff[1];
			}else{
				p_pckt_buff_work =  &_bus->template sPckt.NewBuff[0];

			}


			// ###########################################################################
			// ### Projedu si vsechny Rx packety (je jich <= N).
			// ###########################################################################
			for(uint8_t i = 0; i < p_pckt_buff_work->get_used_cnt(); i++){
				BUSDBG("------\n[RX] Zpracovavam pckt #%d/%d:\n", i, p_pckt_buff_work->get_used_cnt());

				// Vezmu si pointer na pouzivany pckt.
				p_pckt_work = p_pckt_buff_work->get(i);

				// Zkontroluji platnost CRC
				if(is_crc_valid(p_pckt_work) == 0){
					BUSDBG("Poruseny pckt, continue\n");
					sData.uc_demaged_cntr++;

					// Po x poruseneych pcktech smazu buffery (zacnu tvorit pckty od prvniho bytu).
					if(sData.uc_demaged_cntr >= TIMEOUT_ATTEMPT_CNT/2){
						// Vymaze zbytky po kouscich dat, ktere netvori uceleny pckt.
						clear_rx_pckt_buff();
					}
					continue;	// Tento je vadny, pokracuju dalsim.
				}
				sData.uc_demaged_cntr = 0;	// Pckt mel validni CRC, vymazu pocitadlo poskozenych pcktu.


#if defined(TARGET_BYZANCE_WRLSKITG2)  || defined(TARGET_BYZANCE_BUSKITG2)
				// Podpora pro Yodou vynucenou enumeraci zarizeni.
				if(get_data_type(p_pckt_work) == TYPE_EXCHANGE_FORCE){
					BUSDBG("[RX] TYPE_EXCHANGE_FORCE\n");

					//sData.eType = TYPE_EXCHANGE_FORCE;	// Vnutim do datove struktury spravny typ dat.
					state_machine_rx_save_pckt(p_pckt_work, p_pckt_work->pckt.bDataLen);	// Prekopiruju data z pcktu do stand. bufferu.
					state_machine_rx_completed(1, p_pckt_work->pckt.bSrcID, TYPE_EXCHANGE_FORCE);	// Buffery presypu do struktury pro vymenu dat a zavolam callback.
					continue;	// S timhle pcktem uz nic nedelam, pokracuju dalsim.
				}
#endif

				BUSDBG("[RX] PCKT: SrcID=0x%04X, DestID=0x%04X, myShortID=0x%04X, PcktCntr=%03d\n", p_pckt_work->pckt.bSrcID, p_pckt_work->pckt.bDestID, *sItf.psMyShortID, get_pckt_cntr(p_pckt_work));

				// Kontrola, jestli DestinationID v pcktu odpovida memu ID. Pokud neodpovida, pckt neni pro me.
				if(get_pckt_dest_id(p_pckt_work) != *sItf.psMyShortID){
					BUSDBG("[RX] myID=0x%04X, DestID=0x%04X - tento data pckt neni muj (pom=%d, waitForAck=%d).\n", *sItf.psMyShortID, get_pckt_dest_id(p_pckt_work), iPom, _bus->template sPckt.ucWaitForAck);

					_bus->template sPckt.ucWaitForAck = 0;	// Data nebyla pro me, necakam ACK
					continue;
				}

				// Jsem v rezimu Tx (tzn. tato instance vysila data a prijima ACK)? Zpracovavam prichozi ACK.
				iPom = get_ackt_pckt_num(p_pckt_work, sItf.usShortIdTx);

				if((iPom >= 0)){
					BUSDBG("[RX] ACK pckt, num=%d.\n", iPom);
					if(((_bus->template sPckt.ucWaitForAck == 1) || (_bus->template sPckt.ucRepeatTransfer == 1))){
						BUSDBG("[RX] ---- ACK zpracuju.\n");
						_bus->template sPckt.ucRepeatTransfer = 0;

						sData.lLastValidAckNum = iPom;				// Ulozim si cislo potvrzeneho pcktu.
						_bus->template sPckt.ucWaitForAck = 0;		// ACK packet jsem si vyzvedl je je v poradku.
						_bus->template sPckt.usTxAckEveryCntr = 0;	// TX cntr - vynuluji citac pro vyslani vice pcktu v davce (ACK po N pcktech)
						sData.uiTxAttemptCntr = 0;					// Vynuluji pocitadlo nepovedenych pokusu.

						_tout->lLastAck = _tout->read_ms();

						BUSDBG("[RX] ACK cislo %d overeno (pckt celkem %d, tj. #0-#%d).\n", sData.lLastValidAckNum, get_pckt_cnt_all(sData.ulTxDataLen), get_pckt_cnt_all(sData.ulTxDataLen) - 1);
						// Odeslal jsem posledni packet dat?
						if(sData.lLastValidAckNum == (int32_t)(get_pckt_cnt_all(sData.ulTxDataLen) - 1)){
							state_machine_tx_completed(1);
						}
					}else{
						BUSDBG("[RX] ---- ACK zahodim.\n");
					}
					continue;	// return;
				}else if(iPom == -1){
					BUSDBG("[RX] ---- jsou to data.\n");
				}else if(iPom == -2){
					BUSDBG("[RX] ---- Ma to strukturu ACK, ale je poskozeny/neni muj (%d).\n", iPom);
					continue;	// return;
				}


				// Kdyz vysilam, jedine co prijimam jsou ACk packety a ty jsem zpracoval vyse. Proto zde koncim.
				if(_bus->template ucTxActive == 1){
					BUSDBG("[RX] Vysilam, muzu prijimat jen ACK pckty.\n");
					return;		/// ZASADNI CHYBA - melo byt zde continue
				}


				// Ulozim si short ID posledniho dat. pcktu, pouzije se pri navazani na MQTT (preklad short ID odesilatele na full ID).
				sData.sLastDataRxId = (int16_t)get_pckt_src_id(p_pckt_work);
				BUSDBG("[RX] sLastDataRxID=0x%04X.\n", (int16_t) sData.sLastDataRxId);


				// Overim, jestli prijmam ocekavany pckt (tzn. mam prijmuto 0 az 5 a ted cekam 6, nemuzu prijmout 7, 8, atp.)
				iPom = get_pckt_cntr(p_pckt_work);
				if(!((iPom == (sData.lLastValidAckNum + 1)))){
					BUSDBG("[RX] Received DATA - ZAHAZUJI (cekam %d, dostal jsem %d).\n", sData.lLastValidAckNum  + 1, iPom);

					if((sData.lLastValidAckNum  + 1) > iPom){
						BUSDBG("[RX] Posilam vyrovnavaci ACK #%d.\n", iPom);

						create_ack_pckt(&pckt_tx, sData.sLastDataRxId, *(sItf.psMyShortID), (uint32_t)iPom, TYPE_USER_DATA);
						_bus->template	send_pckt(pckt_tx.all, PCKT_SIZE_ALL);
					}
					continue;
				}
				sData.lLastValidAckNum = iPom;			// Poznamenam si cislo potvrzovaciho ACK.
				_tout->lRxTout = _tout->read_ms();		// Poznamenam si cas prijmu (= odlozim mazani Rx bufferu)
				BUSDBG("[RX] Received DATA pck num %d\n", iPom);

				// Spocitam si pocet packetu, ze kterych se data skladaji.
				ulPcktCnt = get_pckt_cnt_all(p_pckt_work);

				// U PRVNIHO packetu rozhoduju o zpusobu vyzvedavani dat (zvlastni situace u velmi dlouhych dat).
				if(iPom == 0){
					_ready = false;	// Prvni packet, protokol obsazen prijmem.

					sData.eType = get_data_type(p_pckt_work);
					state_machine_rx_prepare_buffers(p_pckt_work);	// Pripravim buffery.
					BUSDBG("[GetDataType] FIRST PACKET PROCESSED RIGHT NOW:\n");
					BUSDBG("[GetDataType] First pckt, eType=%d, myID=0x%04X, DestID=0x%04X, SrcID=0x%04X, dataLen=%dB.\n", sData.eType, *sItf.psMyShortID, get_pckt_dest_id(p_pckt_work), get_pckt_src_id(p_pckt_work), get_pckt_length(p_pckt_work));
				}



				// Je aktualne prijaty packet ten POSLEDNI z celych dat? Ano, je posledni.. (-1 ptz pckty cisluju od 0 a v pcktu je jejich pocet)
				if (sData.lLastValidAckNum == (int16_t)(ulPcktCnt - 1)) {
					ulPom = (uint32_t)(get_pckt_length(p_pckt_work) - (ulPcktCnt - 1)*PCKT_SIZE_DATA); // Spocitam si, kolik bytu v poslednim packetu je opravdu datovych.
				}else{
					ulPom = PCKT_SIZE_DATA;	// Datovy packet je plne obsazeny.
				}

				BUSDBG("[RX] Buffer free space = %d/%d (%dB).\n", sData.ulRxBuffSize - sData.ulRxDataCntr ,sData.ulRxBuffSize, ulPom);

				// Zpusobi ulozeni aktualnich dat z packetu preteceni Rx bufferu? Ano..
				if((sData.ulRxDataCntr + ulPom) > sData.ulRxBuffSize){
					state_machine_rx_manage_buffers();
				}

				// Ulozim si cista data z packetu.
				ucSomeDataReceived++;
				state_machine_rx_save_pckt(p_pckt_work, ulPom);
			}	// end for loop


			// Smazu obsah aktualne zpracovaneho bufferu
			p_pckt_buff_work->clear();

			// Pripravim si pckt buffer na prijimani dalsich dat.
			_bus->template sPckt.usRxAckEveryCntr = 0;	// Citac pckt Rx bufferu musi zacinat od 0.

			// Pockam si, az se v ISR dokonci zapis jednoho pcktu.
			while(_bus->template sPckt.NewBuffPtrISR->is_busy() == true);

			// Prohodim pointer na buffer, ktery se pouziva v ISR.
			if(_bus->template sPckt.NewBuffPtrISR == &_bus->template sPckt.NewBuff[0]) {
				_bus->template sPckt.NewBuffPtrISR =  &_bus->template sPckt.NewBuff[1];
			}else{
				_bus->template sPckt.NewBuffPtrISR =  &_bus->template sPckt.NewBuff[0];
			}


			// Pokud v packetech nebyla data, koncim ve funkci.
			if(ucSomeDataReceived == 0){
				return;
			}

			// V pcktech data byla, poslu ACK, ze jsem data prijal (kdyz byl 1 z 3 data pcktu vadny, hold poslu ack jen na ty dva)
			// Idelane se ACk posila pouze 1x za N pcktu.
			create_ack_pckt(&pckt_tx, sData.sLastDataRxId, *(sItf.psMyShortID), (uint32_t)sData.lLastValidAckNum, TYPE_USER_DATA);
			_bus->template	send_pckt(pckt_tx.all, PCKT_SIZE_ALL);
			BUSDBG("[RX] ACK send (%d, %d)\n", sData.lLastValidAckNum, (uint16_t)(ulPcktCnt - 1));


			// Spocitam, kolik DATOVYCH pcktu jeste budu prijimat. Pokud mene nez N, musim to ocekavat.
			_bus->template sPckt.usAckEveryN  = ulPcktCnt - sData.lLastValidAckNum - 1;		// Kolik pcktu mi chybi prijimout.
			if(_bus->template sPckt.usAckEveryN > PCKT_ACK_EVERY){
				_bus->template sPckt.usAckEveryN = PCKT_ACK_EVERY;							// Prijimat budu max N pcktu.
			}
			BUSDBG("[RX] Budu sem dorucovat %d pcktu.\n", _bus->template sPckt.usAckEveryN);


			// Po dokonceni prijmu vsech DATOVYCH packetu transakci zakoncim callbackem a reinitem promennych.
			if(_bus->template sPckt.usAckEveryN == 0){
				_ready = true;	// Prijmuto vse, jsem ready.
				state_machine_rx_completed(1, sData.sLastDataRxId, sData.eType);
				return;
			}
		}*/



		/**********************************************************
		 * ########    ##  ##
		 *    ##        ####
		 *    ##         ##
		 *    ##        ####
		 *    ##       ##  ##
		 * State machine - odesilani packetu z MCU
		 **********************************************************/
		/*void inline state_machine_tx(void){
			uint8_t 					ucTout, ucTout2;
			BasePcktUnionTypeDef		new_tx_pckt;


			for (uint8_t var = 0;  var < 3; var++) {
				IO_BASE_LVL(iotxactiv->write(1);)
				IO_BASE_LVL(iotxactiv->write(0);)
			}


			// Pokud vysilam, zacnu vykonavat prikazy.
			if(_bus->template ucTxActive == 1){
				for (uint8_t var = 0;  var < 4; var++) {
					IO_BASE_LVL(iotxactiv->write(1);)
					IO_BASE_LVL(iotxactiv->write(0);)
				}


				if (sData.uiTxPcktCntr == 0){
					BUSDBG("-------\n[state_machine_tx] FIRST PACKET WILL BE SEND (%d):\n", _bus->template ucTxActive );
				}

				// Kontrola vyprseni timeoutu (na prijeti ACK k poslednimu odeslanemu pcktu), na ACK cekam max TIMEOUT_TX_REPEAT_DELAY
				ucTout = abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lLastAck)) > (int32_t)TIMEOUT_TX_REPEAT_DELAY;
				if(ucTout != 0){ // Timeout vyprsel? Ano..
					BUSDBG("[TX] Vyprsel TIMEOUT na ACK, posledni zname ACK je %d.\n", sData.lLastValidAckNum );
					//BUSDBG("[TX] TIMEOUT %d - %d >  %d, abs(%d), vysl=%d.\n", (int32_t)_tout->read_ms(),  (int32_t)_tout->lLastAck, (int32_t)TIMEOUT_TX_REPEAT_DELAY, abs((int32_t)((int32_t)_tout->read_ms() - (int32_t)_tout->lLastAck)), ucTout);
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

						// Pohlidam si pocet pokusu o opakovane vysilani PACKETU
						if(sData.uiTxAttemptCntr > TIMEOUT_ATTEMPT_CNT - 2){
							state_machine_tx_completed(0);	// Pri prekroceni ukoncim JEDEN pokus o vysilani.
							BUSDBG("[TX] Toto byl posledni pokus o opakovane vyslani PACKETU.\n");


							// Prekrocil jsem pocet POKUSU o cely prenos? Ne jen jednoho packetu.
							if(_repeat_transfer < (REPEAT_TRANSFER - 1)){
								uint32_t pom = _repeat_transfer + 1;	// Ulozim si ho bokem, ptz v send_data se vynuluje. Zaroven inkrementuju.
								BUSDBG("[TX] Cely prenos na BASE vrtve selhal. Zacinam pokus c. %d/%d (bin=%d, data_len=%d, data_type=%d, ready=%d).\n\n\n", _repeat_transfer + 1, REPEAT_TRANSFER, sData.ucBinActive,  sData.ulTxDataLen, sData.eType, (uint32_t)_ready);

								wait_ms(60);	// Pockam chvili
								_ready = true;	// Vynutim, ze je protokol pripraveny vysilat, abych to mohl zopakovat cele.
								if(sData.ucBinActive == 1){
#if defined(TARGET_BYZANCE_YODAG2)
									send_bin(sData.ulTxDataLen, sItf.usShortIdTx, sData.eType);
#endif
								}else{
									send_data(sData.pucTxData, sData.ulTxDataLen, sItf.usShortIdTx, sData.eType);
								}

								// Obnovim citadlo opakovani.
								_repeat_transfer = pom;
							}else{
								// Prenos selhal, dam to vedet vyse.
								// Nedostal jsem vubec zadne ACK? Device je asi mrtvy (vracim true). Navim pridam jeho Short ID.

								BUSDBG("[TX] volani tx failed odsud???\n\n");
								sItf.core_callback_tx_failed.call(sData.eType, sData.lLastValidAckNum == -1 ? 1 : 0, sItf.usShortIdTx);
							}
						}
						sData.uiTxAttemptCntr++;

						IO_CLEAN(ioclean->write(1);)
						IO_CLEAN(ioclean->write(0);)
						IO_CLEAN(ioclean->write(1);)
						IO_CLEAN(ioclean->write(0);)
						clear_rx_pckt_buff();

						BUSDBG("[TX] uiTxAttemptCntr %d/%d.\n", sData.uiTxAttemptCntr, TIMEOUT_ATTEMPT_CNT);
					}else{
						return;  // S opakovanym vysilanim pockam na uplynuti timeoutu.
					}
				}


				// Pokud vysilam data z MCU, muzu vysilat jen iff necekam na provedeni ACK.
				if(((_bus->template sPckt.ucWaitForAck == 0) ) && (sData.lLastValidAckNum < (int32_t)(get_pckt_cnt_all(sData.ulTxDataLen) - 1))){
					//BUSDBG("[TX] Entered, AckWait=%d, %d/%d.\n", _bus->template sPckt.ucWaitForAck, _bus->template sPckt.usTxAckEveryCntr, _bus->template sPckt.usAckEveryN);


				// Prenos binarky (jeji nacteni z FLASHky)
#if defined(TARGET_BYZANCE_YODAG2)
					if((sData.ucBinActive == 1)){
						BUSDBG("BIN ted budu odesilat: uiTxPcktCntr=%d, send=%d/%dB, off=%dB\n", sData.uiTxPcktCntr, sData.uiTxPcktCntr*PCKT_SIZE_DATA, BIN_BLOCK_SIZE * sBin.uiBlockCntr , sData.ulBinOffset);

						// Rozhodnu se, jestli data (co tedka budu posilat) uz prekroci velikost rozsah aktualniho BIN_BLOCK_SIZE
						if(sData.uiTxPcktCntr >= (BIN_BLOCK_CONST * PCKT_ACK_EVERY * (sBin.uiBlockCntr))){
							if(sBin.uiBlockCntr == sBin.uiBlockTotalCnt){
								BUSDBG("BIN vsechny bloky odeslane.\n");
							}
							// Nacist nova a odecist presah z prvnich dat (spojit za sebe)
							sData.ulBinOffset = BIN_BLOCK_SIZE * sBin.uiBlockCntr;	// Potrebuji nize, abych do CreatePckt nasypal spravna data (= offset adresy v ramce)
							sBin.uiBlockCntr++;

							BUSDBG("Offset=%d, BlockCntr=%d\n", sData.ulBinOffset, sBin.uiBlockCntr);

							_extmem->read_data(EXTPART_BINARY, sData.ulBinOffset, (uint8_t *)sBin.pucBin, BIN_BLOCK_SIZE);
							sData.pucTxData = sBin.pucBin;

#ifdef PRTCLDBG_FW
							BUSDBG("BIN Nacitam nova data (%dB):\n",  BIN_BLOCK_SIZE);
							for(uint32_t i = 0; i < 10; i++){
								BUSDBG("0x%02X, ", sData.pucTxData[i]);
							}
							BUSDBG("\n");

#endif
						}
					}
#endif

					for (uint8_t var = 0;  var < 5; var++) {
						IO_BASE_LVL(iotxactiv->write(1);)
						IO_BASE_LVL(iotxactiv->write(0);)
					}


					// Odeslu dalsi packet
					create_data_pckt(&new_tx_pckt, sItf.usShortIdTx, *(sItf.psMyShortID), &(sData.pucTxData[sData.uiTxPcktCntr * PCKT_SIZE_DATA - sData.ulBinOffset]), sData.ulTxDataLen, sData.uiTxPcktCntr, sData.eType);
					_bus->template	send_pckt(new_tx_pckt.all, PCKT_SIZE_ALL);
					sData.uiTxPcktCntr++;	// Posunu se o jeden pckt dal.
					_bus->template sPckt.uiRxIDLast = sItf.usShortIdTx;


					// Vyprsel timeout? Ano..
					if(ucTout != 0){
						_bus->template sPckt.ucRepeatTransfer = 1;
						BUSDBG(" WaitForAck=%d, ucRepeatTransfer=%d\n", _bus->template sPckt.ucWaitForAck , _bus->template sPckt.ucRepeatTransfer);
						return;
					}

					// Pokud uz jsem odeslal N packetu, budu cekat na vyrizeni ACK.
					_bus->template sPckt.usTxAckEveryCntr++;	// Posunu se o jedno ACK
					if(_bus->template sPckt.usTxAckEveryCntr == _bus->template sPckt.usAckEveryN){
						_bus->template sPckt.ucWaitForAck = 1;
					}


					// Odeslal jsem posledni packet dat? Pripravim se na zpracovani psledniho ACK..
					if((sData.uiTxPcktCntr) == get_pckt_cnt_all(sData.ulTxDataLen)){
						_bus->template sPckt.ucWaitForAck = 1;
						BUSDBG("[TX] Prave jsem odeslal posledni data pckt.\n");
					}
				}
			}
		}*/
};





#endif /* PROTOCOL_H */

