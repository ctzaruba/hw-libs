#include "CommunicationInterface.h"




#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER)
	void BusRs485_CallbackRxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Finished %03dB\n\r", Byzance::_pBus->psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");

		/* Byzance::_dev_list->
		Byzance::device_incomming_message();
*/
		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.

	}

	void BusRs485_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
	}

	void BusRs485_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
	}
	void BusRs485_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusRs485_CallbackOverFlow(void){
		BUSDBG_CB((const char*)"***** BUS1 OverFlow Callback.\n\r");
	}


	void BusRs485_CallbackTxFailed(void){
		BUSDBG_CB((const char*)"***** BUS1 Odesilani se pokazilo.\n\r");
	}


	//FIXME odkomentovat
	/*
	void UartWrls_CallbackRxFinished(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Finished Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartWrls_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
	}
	void UartWrls_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long - data available Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackOverFlow(void){
		BUSDBG_CB((const char*)"***** WRLS OverFlow Callback.\n\r");
	}


	void UartWrls_CallbackTxFailed(void){
		BUSDBG_CB((const char*)"***** WRLS Odesilani se pokazilo.\n\r");
	}
*/

#elif defined(TARGET_BYZANCE_BUSKITG2)
	void BusRs485_CallbackRxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Finished Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusRs485_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
	}

	void BusRs485_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
	}
	void BusRs485_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusRs485_CallbackOverFlow(void){
		BUSDBG_CB((const char*)"***** BUS1 OverFlow Callback.\n\r");
	}


	void BusRs485_CallbackTxFailed(void){
		BUSDBG_CB((const char*)"***** BUS1 Odesilani se pokazilo.\n\r");
	}

#elif defined(TARGET_BYZANCE_WRLSKITG2)
	void UartWrls_CallbackRxFinished(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Finished Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
	}

	void UartWrls_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
	}
	void UartWrls_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long - data available Callback = %03dB.\n\r", Wrls.psItf->ulRxDataSize);
		for(uint16_t i = 0; i < Wrls.psItf->ulRxDataSize; i++){
			BUSDBG_CB((const char*)"%c,", Wrls.psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Wrls.psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void UartWrls_CallbackOverFlow(void){
		BUSDBG_CB((const char*)"***** WRLS OverFlow Callback.\n\r");
	}


	void BusRs485_CallbackTxFailed(void){
		BUSDBG_CB((const char*)"***** BUS1 Odesilani se pokazilo.\n\r");
	}
#else
	#error "Unknown target."
#endif









