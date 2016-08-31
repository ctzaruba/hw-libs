#include "CommunicationInterface.h"


#ifdef PRESUNUTO_DO_PROTOCOL_BUS

#if defined(TARGET_BYZANCE_YODAG2)
	void BusRs485_CallbackRxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Finished %03dB\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");

		//BUSDBG_CB("Src Short ID=%d, Src Full ID: %s\n", Byzance::_pBus->psItf->usSrcID, Byzance::_dev_list->get_full_id(Byzance::_pBus->psItf->usSrcID));
		//BUSDBG_CB("[Protocol] Data (len=%d): %s\n", Byzance::_pBus->psItf->ulRxDataLen, Byzance::_pBus->psItf->pucRxData);

		// Zavolam si obsluhu MQTT a predam od device prijata data.
		Byzance::device_incomming_message(
				Byzance::_dev_list->get_full_id(Byzance::_pBus->psItf->usSrcID),
				Byzance::_pBus->psItf->pucRxData);

		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusRs485_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
	}

	void BusRs485_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
	}
	void BusRs485_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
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


	void pokusny_callback(char *){
		BUSDBG_CB("pokusny_callback jede\n");
	}




	void BusWrls_CallbackRxFinished(void){
		BUSDBG_CB((const char*)"***** Wrls Rx Finished %03dB\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");

		//BUSDBG_CB("Src Short ID=%d, Src Full ID: %s\n", Byzance::_pBus->psItf->usSrcID, Byzance::_dev_list->get_full_id(Byzance::_pBus->psItf->usSrcID));
		//BUSDBG_CB("[Protocol] Data (len=%d): %s\n", Byzance::_pBus->psItf->ulRxDataLen, Byzance::_pBus->psItf->pucRxData);

		// Zavolam si obsluhu MQTT a predam od device prijata data.
		Byzance::device_incomming_message(
				Byzance::_dev_list->get_full_id(Byzance::_pBus->psItf->usSrcID),
				Byzance::_pBus->psItf->pucRxData);

		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusWrls_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
	}

	void BusWrls_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
	}
	void BusWrls_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** Wrls Rx Long - data available Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusWrls_CallbackOverFlow(void){
		BUSDBG_CB((const char*)"***** WRLS OverFlow Callback.\n\r");
	}


	void BusWrls_CallbackTxFailed(void){
		BUSDBG_CB((const char*)"***** WRLS Odesilani se pokazilo.\n\r");
	}



#elif defined(TARGET_BYZANCE_BUSKITG2)
	void BusRs485_CallbackRxFinished(void){
		char 		topic_name[MQTT_MAX_TOPIC_SIZE];
	    uint16_t	topic_len;
		char 		payload[MQTT_MAX_PAYLOAD_SIZE];
		uint16_t	payload_len;

		BUSDBG_CB((const char*)"***** BUS1 Rx Finished %03dB\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		/*for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");*/

		BUSDBG_CB("[Protocol] Data (len=%d): %s\n", Byzance::_pBus->psItf->ulRxDataLen, Byzance::_pBus->psItf->pucRxData);

		// Prevedu protokol na MQTT format.
		convert_protocol_to_mqtt(topic_name, &topic_len, payload, &payload_len, Byzance::_pBus->psItf->pucRxData, (char *)"");

		/*
		 * TODO: Viktor
		 * Communication interface je asi nižší vrstva, než Byzance::cokoliv
		 * z nižší vrstvy nemůžeš volat vyšší vrstvu, aby to bylo logické
		 *
		 * Tento callback by měl být v takovém případě asi součást BYZANCE_YodaG2
		 * analogicky pro ostatní podobné zaregistrované callbacky
		 */

		// Predam data ke zpracovani
		Byzance::device_incomming_message(topic_name, topic_len, payload, payload_len);

		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusRs485_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** BUS1 Tx Finished Callback - ALL SEND.\n\r");
	}

	void BusRs485_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long Data Detected Callback.\n\r");
	}
	void BusRs485_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** BUS1 Rx Long - data available Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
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
	void BusWrls_CallbackRxFinished(void){
	    char 		topic_name[MQTT_MAX_TOPIC_SIZE];
		char 		payload[MQTT_MAX_PAYLOAD_SIZE];
		uint16_t	payload_len;


		BUSDBG_CB((const char*)"***** Wrls Rx Finished %03dB\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		/*for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");*/

		BUSDBG_CB("[Protocol] Data (len=%d): %s\n", Byzance::_pBus->psItf->ulRxDataLen, Byzance::_pBus->psItf->pucRxData);



		// Prevedu protokol na MQTT format.
		convert_protocol_to_mqtt(topic_name, payload, &payload_len, Byzance::_pBus->psItf->pucRxData, "");

		// Predam data ke zpracovani
		Byzance::device_incomming_message(topic_name, payload, payload_len);

		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusWrls_CallbackTxFinished(void){
		BUSDBG_CB((const char*)"***** WRLS Tx Finished Callback - ALL SEND.\n\r");
	}

	void BusWrls_CallbackRxLongData(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long Data Detected Callback.\n\r");
	}
	void BusWrls_CallbackRxLongPart(void){
		BUSDBG_CB((const char*)"***** WRLS Rx Long - data available Callback = %03dB.\n\r", Byzance::_pBus->psItf->ulRxDataLen);
		for(uint16_t i = 0; i < Byzance::_pBus->psItf->ulRxDataLen; i++){
			BUSDBG_CB((const char*)"%c,", Byzance::_pBus->psItf->pucRxData[i]);
		}
		BUSDBG_CB((const char*)"%\n\r");
		Byzance::_pBus->psItf->ucRxFlag = 0;	// Smazu flag, tzn. data jsem si vyzvedl.
	}

	void BusWrls_CallbackOverFlow(void){
		BUSDBG_CB((const char*)"***** WRLS OverFlow Callback.\n\r");
	}


	void BusWrls_CallbackTxFailed(void){
		BUSDBG_CB((const char*)"***** WRLS Odesilani se pokazilo.\n\r");
	}
#else
	#error "Unknown target."
#endif


#endif






