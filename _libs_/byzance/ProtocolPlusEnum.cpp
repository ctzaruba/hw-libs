/*
 * ProtocolPlusEnum.h
 *
 *  Created on: 29. 3. 2017
 *      Author: Viktor
 */


#include "ProtocolPlusCore.h"
#include "ProtocolPlusEnum.h"
#include "LedModule.h"
#include "byzance_debug.h"



ProtocolPlusEnum::ProtocolPlusEnum(ProtocolBase * base, ProtocolPlusCore * core){
	_base = base;
	_core = core;
	_my_itf = _base->get_my_itf();

	_plus_enum.state = ENUM_STATE_STARTUP;
	_plus_enum.failed_timeout.countdown_ms(ID_REPEAT_PERIOD + rand() % ID_REPEAT_PERIOD);	// Countdown zneuzity na zpozdene odstartovani enuemrace
};







	 void ProtocolPlusEnum::state_machine(void){
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
#if defined(TARGET_BYZANCE_WRLSKITG2)
		// Mam navratit na vychozi komunikacni HW adresu bezdratu?
		//if((_plus_enum.radio_back_bool) && (timeout_expired(_timer->read_ms(), _plus_enum.radio_back_time, 300))){
		 if(_plus_enum.radio_back_bool && _plus_enum.radio_back_time.expired()){
			 _plus_enum.radio_back_bool = false;
			_base->_driver->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
			_base->_driver->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
		}
#endif


		// Je enumerace uz hotova?
		if(_plus_enum.state == ENUM_STATE_FINISHED){
			return;	// Ano, koncim zde.
		}


		// Po startu zarizeni pockam nejaky cas a pak zacnu zkouset enumeraci.
		if(_plus_enum.state == ENUM_STATE_STARTUP){
			// Na zacatku startu enuemraci zneuzuji countdown na timeout a odpocitam si zacatek enumerace
			if(!_plus_enum.failed_timeout.expired()){
				return;
			}


#if defined(TARGET_BYZANCE_WRLSKITG2)
			// Na service adresy drzim pusu, tj. dokud jsem nechytil beacon s adresou, nic nedelam.
			if(_base->_driver->get_nrf_tx_address() == RADIO_NRF_ADDRESS_SERVICE){
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][E][DEV] my_radio_address=0x%08X, service=0x%08X\n", print_itf(*_my_itf),_bus->get_pckt()->get_nrf_tx_address(), RADIO_NRF_ADDRESS_SERVICE);
#endif
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][E][DEV] ENUM_STATE_STARTUP\n", print_itf(*_my_itf));


			// Init. promennych.
			_plus_enum.repeat = 0;
			LedModule::set(LED_ID_RED, 1);
			_plus_enum.state = ENUM_STATE_NONE;
		}

		// Postaram se o selhanou enumeraci
		if(_plus_enum.state == ENUM_STATE_FAILED){
			// Zmenim si adresu na vychozi.
			_base->set_my_short_id(SHORT_ID_DEV_DEF);

			// Zhasnu lEDku
			LedModule::set(LED_ID_RED, 0);


			// Vyprsel timeout? Zkusim to znovu.
			//if(timeout_expired(_timer->read_ms(), _plus_enum.repeat_time, ID_REPEAT_PERIOD + _plus_enum.repeat_time_rand)){
			if(_plus_enum.repeat_time.expired()){
				_plus_enum.repeat++;
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] ENUM_STATE_FAILED - timeout passed\n", print_itf(*_my_itf));

				// Kdyz prekrocim pocet pokusu, uz se na to vykaslu.
				if(_plus_enum.repeat > (ID_REPEAT_ATTEMPT - 1)){
					_plus_enum.state = ENUM_STATE_FINISHED;

#if defined(TARGET_BYZANCE_WRLSKITG2)
					// Bezdrat nahodim zpet do SERVICE adresy, aby mohl chytit dalsi beacon.
					_base->_driver->set_nrf_tx_address(RADIO_NRF_ADDRESS_SERVICE);
					_base->_driver->set_nrf_rx_address(RADIO_NRF_ADDRESS_SERVICE);
#endif
					PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] Vycerpany vsechny pokusy o enumeraci, device mrtvy.", print_itf(*_my_itf));
					return;
				}
				// Zkusim to cele znovu.
				_plus_enum.state = ENUM_STATE_NONE;
			}
		}


		// Jeste jsem s ni ani nezacal?
		if(_plus_enum.state == ENUM_STATE_NONE){
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][E][DEV] ENUM_STATE_NONE\n", print_itf(*_my_itf));
			_plus_enum.state = ENUM_STATE_PROGRESS;		// Zacnu

			_plus_enum.failed_timeout.countdown_ms(ID_REPEAT_PERIOD - ID_REPEAT_PERIOD / 4);	// jak dlouho mam na to, aby algoritmus pokus o enumeraci dokoncil.
			_plus_enum.repeat_time.countdown_ms(rand() % (ID_REPEAT_PERIOD/2) + (_plus_enum.repeat + 1) * ID_REPEAT_PERIOD);	// Nageneruju si nahodne cekani pro priste.

			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][DEV] Enumerace zacala %d/%d, next attempt in=%dms\n", print_itf(*_my_itf), _plus_enum.repeat + 1, ID_REPEAT_ATTEMPT, _plus_enum.repeat_time.left_ms());

			// Ziskam sve FULL ID a ulozim ho do struktury.
			char pole[28];
			get_full_id(pole);
			pole[FULL_ID_LENGTH] = '\0';

			/*strncpy((char *) temp_enum_pckt.item.full_id, pole, FULL_ID_LENGTH + 1);
			temp_enum_pckt.item.full_id[FULL_ID_LENGTH] = '\0';
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][DEV] Pole Full ID = %s.\n", print_itf(*_my_itf), pole);
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][DEV] My Full ID = %s.\n", print_itf(*_my_itf), (char *) _transaction_enum.item.full_id); */


			strncpy((char *) _transaction_enum.item.full_id, pole, FULL_ID_LENGTH + 1);
			_transaction_enum.item.full_id[FULL_ID_LENGTH] = '\0';
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][DEV] Pole Full ID = %s.\n", print_itf(*_my_itf), pole);
			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][DEV] My Full ID = %s.\n", print_itf(*_my_itf), (char *) _transaction_enum.item.full_id);

			// Jde o prvni krok enumerace.
			_transaction_enum.item.step = ID_EXCHANGE_STEP_1;
			_transaction_enum.item.short_id = SHORT_ID_DEV_ENUM;
			_transaction_enum.item.type = ENUM_PCKT_TYPE_EN;

			// Vyplnim HLAVICKU PLUS vrstvy.
			_transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			_transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			_transaction_enum.item.head.item.bCRC = 0x50;	// todo doplnit crc


			/*bool pom = _bus->get_base()->is_ready();
			if(!pom){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Base NOT ready A (%d).\n", print_itf(*_my_itf), pom);
				//plus_all.state = PLUS_STATE_READY;	// Hodim se do ready, abych mohl do tohoto case vstoupit znovu.
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> TX 21 B\n", print_itf(*_my_itf));
				return;
			}

			// Smazu doted vsechny prijate pckty.
			_bus->get_base()->clear_pckt_buffers();*/

			// Zmenim si moje short ID.
			_base->set_my_short_id(SHORT_ID_DEV_ENUM);


			// Druha kontrola.
			/*pom = _bus->get_base()->is_ready();
			if(!pom){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Base NOT ready B (%d).\n", print_itf(*_my_itf), pom);
				//plus_all.state = PLUS_STATE_READY;		// Hodim se do ready, abych mohl do tohoto case vstoupit znovu.
				_plus_enum.state = ENUM_STATE_FAILED;		// todo pridal jsem 160217- ckema od toho mensi kolize n asbernici diky preladeni se na default short id pri neuspesnem pokusu
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> TX 21 C\n", print_itf(*_my_itf));
				return;
			}*/

			// Odeslu to ven z Device - pokud to selhalo, rovnou se na to vykaslu
			if(_core->plus_core_scheduler_add(_transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, SHORT_ID_YODA, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
				_plus_enum.state = ENUM_STATE_FAILED;
			}
		}


		if(_plus_enum.state == ENUM_STATE_PROGRESS){
			// Pokud jsem od posledniho zacatku enumerace jeste v progressu, pravdepodobne se to pokazilo. Zacnu znova.
			if(_plus_enum.failed_timeout.expired()){
				_plus_enum.state = ENUM_STATE_FAILED;
			}
		}
#endif
	}


	/**
	 * Pripraveni promennych na znovuopakovani enuemrace (enum state machine to odstaruje sam).
	 */
	void ProtocolPlusEnum::plus_enum_process_failed_operation(void){
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Enum process failed\n", print_itf(*_my_itf));

		_plus_enum.state = ENUM_STATE_FAILED;

		// Smazu doted vsechny prijate pckty.
		//_bus->get_base()->clear_pckt_buffers();

		// Zmenim si adresu na klidovou (neenumeracni).
		_base->set_my_short_id(SHORT_ID_DEV_DEF);
	}


	/**
	 * Odstartuje vynucenou enumeraci (jeji opakovani).
	 * Kdyz na odesilani teto zpravy nevyjde cas (BASE porad obsazena), neresi se to.
	 * Bude na vyssi vrstve, aby si to zopakovala. Taky tyto prikazy posilam bez ACK.
	 *
	 * Zprava funguje jak na unicast, tak broadcast.
	 */
	uint8_t ProtocolPlusEnum::plus_enum_force(bool broadcast, bool brute, int16_t device_index){
#if defined(TARGET_BYZANCE_YODAG2)
		bool 						need_ack;
		char 						pole[30];
		char* 						full_id = NULL;
		StateEnum_TypeDef 			dev_state;
		int16_t 					dest_short_id;
		ItfEnum_TypeDef 			itf;

		PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] Enum force\n", print_itf(*_my_itf));


		// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
		if(DevList::lock() != DEVLIST_OK){
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] DevList::lock() failed\n", print_itf(*_my_itf));
			return 6;
		}
		PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 1\n", print_itf(*_my_itf));


		if(broadcast) {
			if(brute) {
				_transaction_enum.item.type = ENUM_PCKT_TYPE_BROADCAST_BRUTE;
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] ENUM_PCKT_TYPE_BROADCAST_BRUTE\n", print_itf(*_my_itf));
			} else {
				_transaction_enum.item.type == ENUM_PCKT_TYPE_BROADCAST_SOFT;
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] ENUM_PCKT_TYPE_BROADCAST_SOFT\n", print_itf(*_my_itf));
			}
			need_ack = false;
			dest_short_id = SHORT_ID_BROADCAST;	//SHORT_ID_DEV_DEF;
		} else {
			if (DevList::get_short_id_at_index(&dest_short_id, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] short id se NEPODARILo zjistit!\n\n", print_itf(*_my_itf));
				//plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 46 A\n", print_itf(*_my_itf));
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 1 A\n", print_itf(*_my_itf));
				return 5;
			}


			if (DevList::get_itf_at_index(&itf, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] interface se NEPODARILo zjistit!\n\n", print_itf(*_my_itf));
				//plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 46 B\n", print_itf(*_my_itf));
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 1 B\n", print_itf(*_my_itf));
				return 7;
			}


			// Kontrola a inkrementace hodnoty activity cntru.
			unsigned char activity_cntr = 0;
			if(DevList::get_activity_cntr_at_index(&activity_cntr, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] DevList ERROR.\n", print_itf(*_my_itf));
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s] 4\n", print_itf(*_my_itf));
				return 10;
			}

			StateEnum_TypeDef	state;
			if(DevList::get_state_at_index(&state, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 46 C\n", print_itf(*_my_itf));
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s] 4\n", print_itf(*_my_itf));
				return 11;
			}


			// FIXME posledni OR je nove pridany - tezko rict, jak se to v praxi chova
			// FIXME posledni OR je nove pridany - tezko rict, jak se to v praxi chova
			// FIXME posledni OR je nove pridany - tezko rict, jak se to v praxi chova
			// Kdyz ma device jeste vychozi ID a nebo neznam jeho interface, poslu to na broadcast
			if ((dest_short_id == SHORT_ID_DEV_DEF) || ((itf != ITF_NRF) && (itf != ITF_RS485)) || (((activity_cntr % 2) == 0) && (state == DEV_STATE_ALIVE))){
				_transaction_enum.item.type = ENUM_PCKT_TYPE_BROADCAST_DEF;
				dest_short_id = SHORT_ID_BROADCAST;		//SHORT_ID_DEV_DEF;
				need_ack = false;

				PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] (activity_cntr % 2) == 0: -> FAKE BROADCAST\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] ENUM_PCKT_TYPE_BROADCAST_DEF\n", print_itf(*_my_itf));
			} else {
				_transaction_enum.item.type = ENUM_PCKT_TYPE_UNICAST;
				need_ack = true;
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] ENUM_PCKT_TYPE_UNICAST\n", print_itf(*_my_itf));
			}
		}
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] device_index=%d, short_id=0x%02X\n", print_itf(*_my_itf), device_index, dest_short_id, _transaction_enum.item.type);


		// Podle parametru rozhoduju, o jaky typ enuemrace pujde.
		/*if((type == ENUM_PCKT_TYPE_BROADCAST_BRUTE)){	// || (dest_short_id == SHORT_ID_BROADCAST) ){
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_BROADCAST_BRUTE;	// Nekontroluju full id u prijemce, nemusim ted nic poslat.
			need_ack = false;
			PROT_PLUS_ENUM("[PLUS][ENUM] device_index=0x%02X, BROADCAST_BRUTE\n", device_index, temp_enum_pckt.item.type);

		}else if((dest_short_id == SHORT_ID_DEV_DEF) ){		// type == ENUM_PCKT_TYPE_BROADCAST_SOFT){
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_BROADCAST_SOFT;	// Nekontroluju full id u prijemce, nemusim ted nic poslat.
			need_ack = false;
			PROT_PLUS_ENUM("[PLUS][ENUM] device_index=0x%02X, BROADCAST_SOFT\n", device_index, temp_enum_pckt.item.type);
		}else if(type == ENUM_PCKT_TYPE_UNICAST){
			temp_enum_pckt.item.type = ENUM_PCKT_TYPE_UNICAST;
			need_ack = true;
			PROT_PLUS_ENUM("[PLUS][ENUM] device_index=0x%02X, UNICAST (%d)\n", device_index, temp_enum_pckt.item.type);
		}*/
#if PROT_PLUS_BIN_ENABLE
		sprintf((char*) temp_enum_pckt.item.dev_full_id, "CHCI_ZNOVA_ENUMEROVAT");	// Debug text.
#endif

		// Pro unicast a default_broadcast najdu full id + short_id, s kterym pracuji a pribalim ho do zpravy.
		if((_transaction_enum.item.type == ENUM_PCKT_TYPE_UNICAST) || (_transaction_enum.item.type == ENUM_PCKT_TYPE_BROADCAST_DEF)){
			if (DevList::get_full_id_at_index(&full_id, device_index) != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] full se NEPODARILo zjistit!!!\n\n", print_itf(*_my_itf));
				//plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 47\n", print_itf(*_my_itf));
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 2\n", print_itf(*_my_itf));
				return 2;
			}else{
				memcpy(_transaction_enum.item.full_id, full_id, FULL_ID_LENGTH + 1);		// Vykopiruju vcetne terminacni nuly.
				_transaction_enum.item.full_id[FULL_ID_LENGTH] = '\0';
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E] full = %s\n", print_itf(*_my_itf), (char *)_transaction_enum.item.full_id);
			}
		}/*else{
			// Kdyz je adresa SHORT_ID_DEV_DEF, nevim kam to poslat. Poslu na broadcast.
			dest_short_id = SHORT_ID_BROADCAST;
		}*/

		_transaction_enum.item.short_id = 0;	// Dummy data - polozka uzitecna az v samotnem procesu enumerace.
		_transaction_enum.item.step 	= 0;	// Dummy data - polozka uzitecna az v samotnem procesu enumerace.


		// Vyplnim HLAVICKU PLUS vrstvy.
		_transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
		_transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
		_transaction_enum.item.head.item.bCRC = 0x51;	// todo doplnit crc

		// Pro unicast zjistim, na jakem interface zarizeni bezi.
		/*if(temp_enum_pckt.item.type == ENUM_PCKT_TYPE_UNICAST){
			// Pro bezdraty posilam vzdy na vychozi adresu (slozena enuemrace)
			if (DevList::get_state(&dev_state, dest_short_id) != DEVLIST_OK){
				PROT_PLUS_ENUM("[PLUS][ENUM] dev_state se NEPODARILo zjistit!!!\n\n");
				return 4;
			}
		}*/

		// Pro unicast zjistim, na jakem interface zarizeni bezi.
		if (DevList::get_state_at_index(&dev_state, device_index) != DEVLIST_OK){
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] dev_state se NEPODARILo zjistit!!!\n\n", print_itf(*_my_itf));
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 3\n", print_itf(*_my_itf));
			return 4;
		}

		DevList::print_state_list(dev_state, pole);
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] short_id=0x%02X, state=%s, %s\n", print_itf(*_my_itf), dest_short_id, pole, _transaction_enum.item.type == ENUM_PCKT_TYPE_UNICAST ? "UNICAST" : "BROADCAST_xxx");

		DevList::unlock();
		PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 4\n", print_itf(*_my_itf));

		// Necham to odeslat nizsimi vrstvami.
		if(_core->plus_core_scheduler_add(_transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, dest_short_id, false, need_ack) < 0){
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
			return 12;
		}
#endif
		return 0;
	}

	/**
	 *
	 */
//	void ProtocolPlusEnum::plus_enum_callback_rx_finished(EnumTransactionStructTypeDef * incomming_data){


	void ProtocolPlusEnum::plus_enum_callback_rx_finished(PureRxDataStructTypeDef * rx_data){
		PROT_PLUS_ENUM_INFO("[PLUS][%s][U] Rx finished\n", print_itf(*_my_itf));;

		EnumTransactionStructTypeDef * enum_data = (EnumTransactionStructTypeDef *) rx_data->data;

		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] Enum Rx finished\n", print_itf(*_my_itf));
		PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] full_id=%s, shor_id=%d, step=%d, type=%d\n", print_itf(*_my_itf), enum_data->item.full_id, (uint32_t) enum_data->item.short_id,  enum_data->item.step,  enum_data->item.type);


		switch(enum_data->item.type){
			case ENUM_PCKT_TYPE_EN:
			case ENUM_PCKT_TYPE_DIS:
				plus_enum_process(enum_data);	// Enuemrace po spusteni device (Yoda + Device).
				break;
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
			case ENUM_PCKT_TYPE_BROADCAST_BRUTE:
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E] ****** ENUM_PCKT_TYPE_REPEAT_BROADCAST_BRUTE ******\n\n", print_itf(*_my_itf));
				_plus_enum.state = ENUM_STATE_STARTUP;						// Odstartuju novou enumeraci.
				//_core->plus_all.state = PLUS_STATE_READY;							// FIXME pridano kvuli uvaznuti 05012017
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 40\n", print_itf(*_my_itf));
				_base->set_my_short_id(SHORT_ID_DEV_DEF);	// Nastavim vychozi adresu radeji rovnou zde.
				break;

			case ENUM_PCKT_TYPE_BROADCAST_SOFT:
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E] ****** ENUM_PCKT_TYPE_REPEAT_BROADCAST_SOFT ******\n\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] my_state=%d, my_id=0x%02X\n", print_itf(*_my_itf), _base->get_my_state(), _base->get_my_short_id());

				if((_base->get_my_state() != DEV_STATE_ENUMERATED) && (_base->get_my_state() != DEV_STATE_DISCONNECTED)){
					PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] restart enumerace\n", print_itf(*_my_itf));
					_plus_enum.state = ENUM_STATE_STARTUP;						// Odstartuju novou enumeraci.
					//_core->plus_all.state = PLUS_STATE_READY;							// FIXME pridano kvuli uvaznuti 05012017
					//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 41\n", print_itf(*_my_itf));
					_base->set_my_short_id(SHORT_ID_DEV_DEF);	// Nastavim vychozi adresu radeji rovnou zde.
				}else{
					PROT_PLUS_ENUM_TRACE("[PLUS][%s][E] Neni enuemrace pro me.\n", print_itf(*_my_itf));
					//_core->plus_all.state = PLUS_STATE_READY;							// FIXME pridano 26012017
					//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 42\n", print_itf(*_my_itf));
				}
				break;

			case ENUM_PCKT_TYPE_UNICAST:
			case ENUM_PCKT_TYPE_BROADCAST_DEF:
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E] ****** ENUM_PCKT_TYPE_REPEAT_UNICAST ******\n\n", print_itf(*_my_itf));
				char pole[30];
				get_full_id((char *) pole);

				if(strncmp(pole, (char *)enum_data->item.full_id, FULL_ID_LENGTH) == 0){
					PROT_PLUS_ENUM_INFO("[PLUS][%s][E] Full ID je moje\n", print_itf(*_my_itf));
					_plus_enum.state = ENUM_STATE_STARTUP;						// Odstartuju novou enumeraci.
					//_core->plus_all.state = PLUS_STATE_READY;							// FIXME pridano kvuli uvaznuti 05012017
					//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 43\n", print_itf(*_my_itf));
					_base->set_my_short_id(SHORT_ID_DEV_DEF);	// Nastavim vychozi adresu radeji rovnou zde.
				}else{
					//_core->plus_all.state = PLUS_STATE_READY;							// FIXME pridano 26012017
					//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 44\n", print_itf(*_my_itf));
					PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E] Neni enuemrace pro me ", print_itf(*_my_itf));
					PROT_PLUS_ENUM_DEBUG("my_full=%s, ", pole);
					PROT_PLUS_ENUM_DEBUG("get_full=%s\n",(char *)enum_data->item.full_id);
				}
				break;
#endif
			default:
				//_core->plus_all.state = PLUS_STATE_READY;							// FIXME pridano 26012017
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> Ready 45\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] ERROR - unknown type: %d\n\n\n", print_itf(*_my_itf), enum_data->item.type);
		}
	}


	/**
	 *
	 */
	//void ProtocolPlusEnum::plus_enum_callback_tx_finished(EnumTransactionStructTypeDef * var){
	void ProtocolPlusEnum::plus_enum_callback_tx_finished(const PureTxDataStructTypeDef * tx_data){
		PROT_PLUS_ENUM_INFO("[PLUS][%s][E] Tx finished\n", print_itf(*_my_itf));;

		EnumTransactionStructTypeDef * enum_data = (EnumTransactionStructTypeDef *) tx_data->data;

		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Enum Tx finished\n", print_itf(*_my_itf));
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] var->item.step=%d, var->item.type=%d\n", print_itf(*_my_itf), enum_data->item.step, enum_data->item.type);

#if defined(TARGET_BYZANCE_YODAG2)
		if(enum_data->item.step == ID_EXCHANGE_STEP_4){
			PROT_PLUS_ENUM_INFO("[PLUS][%s] Volam callback new_device_found: %s\n", print_itf(*_my_itf), (char *) _plus_enum.full_id);

			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] DevList::lock() failed\n", print_itf(*_my_itf));
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 23 B\n", print_itf(*_my_itf));
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 2\n", print_itf(*_my_itf));
			DevList::set_state(enum_data->item.short_id, DEV_STATE_ENUMERATED);				// Aktualizovat stav zarizeni.
			DevList::set_activity_cntr((char *) _plus_enum.full_id, 0);
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 5\n", print_itf(*_my_itf));

			if(_sender_callback_new_device_found){
				_sender_callback_new_device_found.call((char *)_plus_enum.full_id);
			}
			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 23 A\n", print_itf(*_my_itf));

		// Zakazana enuemrace
		} else if((enum_data->item.step == ID_EXCHANGE_STEP_2) && (_plus_enum.state == ENUM_STATE_FINISHED)){
			PROT_PLUS_ENUM_INFO("[YODA][%s] >>> ENUMERACE ZAKAZANA - tx finished callback\n", print_itf(*_my_itf));

			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] DevList::lock() failed\n", print_itf(*_my_itf));
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 24 B\n", print_itf(*_my_itf));
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 3\n", print_itf(*_my_itf));
			DevList::set_state(enum_data->item.short_id, DEV_STATE_DISCONNECTED);
			DevList::set_activity_cntr((char *) _plus_enum.full_id, 0);
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 6\n", print_itf(*_my_itf));

			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 24 A\n", print_itf(*_my_itf));
		// Yoda odeslal jsem prikaz pro opakovanou enumeraci. Prikaz odeslan, zde zpracovani:
		} else if(enum_data->item.type == ENUM_PCKT_TYPE_UNICAST){
			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 25 A\n", print_itf(*_my_itf));
		} else if(enum_data->item.type == ENUM_PCKT_TYPE_BROADCAST_DEF){
			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 25 B\n", print_itf(*_my_itf));
		} else if((enum_data->item.type == ENUM_PCKT_TYPE_BROADCAST_SOFT)){
			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 26 A\n", print_itf(*_my_itf));
		} else if((enum_data->item.type == ENUM_PCKT_TYPE_BROADCAST_BRUTE)){
			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 26 B\n", print_itf(*_my_itf));
		}
#endif
	}



	void ProtocolPlusEnum::plus_enum_callback_tx_failed(void){
		PROT_PLUS_ENUM_ERROR("[PLUS][%s] Enum Tx Failed\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
		PROT_PLUS_ENUM_TRACE("[PLUS][%s] Pred callbackem\n", print_itf(*_my_itf));
		if(_sender_callback_enum_tx_failed){
			_sender_callback_enum_tx_failed.call();
		}

		// U Yody znamena nepovedena enumerace, ze ukoncim aktivitu vrstvy a cekam na dalsi udalosti.
		//_core->plus_all.state = PLUS_STATE_READY;
		//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 20 C\n", print_itf(*_my_itf));
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Enumerace se nepovedla a korektne ukoncim jeden pokus.
		// Zavolam fci pro zrusim enumeracni pokusu a pripraveni se na novy.
		// Fce enum_state_machine() se o dalsi pokus postara sama.

		// Hodim se do stavu ready, abych nic neblokoval.
		//_core->plus_all.state = PLUS_STATE_READY;
		//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 20 B\n", print_itf(*_my_itf));

		plus_enum_process_failed_operation();
#endif
	}




/**
 * Funkce volana callbackem plus_enum_callback_rx_finished pro zpracovani dorucenych dat enumerace (= vlastni proces enumerace).
 */
void ProtocolPlusEnum::plus_enum_process(EnumTransactionStructTypeDef * incomming_data){
	//EnumTransactionStructTypeDef		temp_enum_pckt;
	switch(incomming_data->item.step){
#if defined(TARGET_BYZANCE_YODAG2)
		// Vykonava YODA: device mu poslal 1. zpravu se svym full ID
		case ID_EXCHANGE_STEP_1:
			PROT_PLUS_ENUM_INFO("\n[PLUS][%s][E] ID_EXCHANGE_STEP_1\n", print_itf(*_my_itf));

			// Budu pracovat s Devlistem. Pokud se mi ho nepodari zamknout, hlasim chybu.
			if(DevList::lock() != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] DevList::lock() failed\n", print_itf(*_my_itf));
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 27 B\n", print_itf(*_my_itf));
				return;
			}
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][lock] 4\n", print_itf(*_my_itf));
			DevList::add_device(&(_plus_enum.short_id), (char *) incomming_data->item.full_id, false);	// Pridam Device do listu, ulozim jeho short id do prac. struktury.
			DevList::set_itf((char *) incomming_data->item.full_id, *_my_itf);						// Ulozit interface, kde zarizeni komunikuje.
			DevList::set_state((char *) incomming_data->item.full_id, DEV_STATE_ALIVE);				// Aktualizovat stav zarizeni.
			memcpy(_plus_enum.full_id, incomming_data->item.full_id, FULL_ID_LENGTH + 1);	// Ulozim si do prac. struktuy jeste full ID
			PROT_PLUS_ENUM_INFO("[PLUS][%s][E][YODA] Device full ID=%s, short ID=0x%02X, %s\n", print_itf(*_my_itf), (char *)_plus_enum.full_id, (int16_t)_plus_enum.short_id, *_my_itf == ITF_RS485 ? "ITF_RS485" : (* _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));

			// jistim, jestli ma Device saved status.
			bool temp_saved;
			if(DevList::is_saved(&temp_saved, (char *) incomming_data->item.full_id) != DEVLIST_OK){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][YODA] Chyba pri vycitani save statusu, Device full ID=%s.\n", print_itf(*_my_itf), (char *)incomming_data->item.full_id);
				_plus_enum.state = ENUM_STATE_FINISHED;

				//_core->plus_all.state = PLUS_STATE_READY;
				DevList::unlock();
				PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 7 A\n", print_itf(*_my_itf));
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 27 A\n", print_itf(*_my_itf));
				return;
			}
			DevList::unlock();
			PROT_PLUS_ENUM_TRACE("[PLUS][%s][unlock] 7 B\n", print_itf(*_my_itf));

			// Device neni saved, nebudu delat celou enumeraci.
			if(temp_saved == false){
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E][YODA] Enumerace budu zakazovat, Device full ID=%s.\n", print_itf(*_my_itf), (char *)_plus_enum.full_id);
				_transaction_enum.item.type = ENUM_PCKT_TYPE_DIS;		// Enumeraci chci zakazat.
				_plus_enum.state = ENUM_STATE_FINISHED;

				//plus_state = PLUS_STATE_READY;	// Tady ne, transakce konci az po TX_finished callbacku
			}else {
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E][YODA]  Enumerace povolena. Device full ID=%s, short ID=0x%0X, %s\n", print_itf(*_my_itf), (char *) _plus_enum.full_id, (int16_t)_plus_enum.short_id, *_my_itf == ITF_RS485 ? "ITF_RS485" : (* _my_itf == ITF_NRF ? "ITF_NRF" : "ITF_ERR"));
				_transaction_enum.item.type = ENUM_PCKT_TYPE_EN;		// Enumerace povolena.
				_plus_enum.state = ENUM_STATE_PROGRESS;
			}


			// Pripravim si pckt pro odeslani zpatky
			memcpy(_transaction_enum.item.full_id, _plus_enum.full_id, FULL_ID_LENGTH + 1);	// Nakopiruju Full ID
			_transaction_enum.item.step = ID_EXCHANGE_STEP_2;		// Jde o DRUHY krok enumerace.
			_transaction_enum.item.short_id = _plus_enum.short_id;	// Zapisu prirazeno short id
			_transaction_enum.item.yoda_hash = get_chip_hash();	// Poslu hash Yody do device.

			// Vyplnim HLAVICKU PLUS vrstvy.
			_transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			_transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			_transaction_enum.item.head.item.bCRC = 0x52;	// todo doplnit crc

			// Odeslu to do Device zpatky.
			if(_core->plus_core_scheduler_add(_transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, incomming_data->item.short_id, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
				break;
			}

			PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] plus_enum_process - FINISHED OK\n", print_itf(*_my_itf));
			break;
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Vykonava Device: Yoda mu poslal full + short ID.
		case ID_EXCHANGE_STEP_2:
			PROT_PLUS_ENUM_INFO("\n[PLUS][ENUM] ID_EXCHANGE_STEP_2\n", print_itf(*_my_itf));
			char pole[30];

			get_full_id(pole);			// Ziskam svoje full ID.

			// Pokud se Full ID lisi, je to chyba.
			if(strncmp((char *) incomming_data->item.full_id, pole, FULL_ID_LENGTH + 1) != 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] Nesedi overovane full ID, zahazuju data.\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] get=%s, expect=%s\n", print_itf(*_my_itf), incomming_data->item.full_id, pole);
				_plus_enum.state = ENUM_STATE_FAILED;
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 28\n", print_itf(*_my_itf));
				return;
			}

			// Zmenim si adresu at budu nebo nebude enumerovany.
			_base->set_my_short_id(incomming_data->item.short_id);

			// Byla enumerace zakazana?
			if(incomming_data->item.type == ENUM_PCKT_TYPE_DIS){
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E][DEV]    >>> ENUMERACE ZAKAZANA. UKONCENO (my_short_id=0x%02X).\n", print_itf(*_my_itf), _base->get_my_short_id());
				_base->set_my_state(DEV_STATE_DISCONNECTED);

#if defined(TARGET_BYZANCE_WRLSKITG2)
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E][DEV]    >>> Prechod na RADIO_NRF_ADDRESS_SERVICE\n", print_itf(*_my_itf));
				_plus_enum.radio_back_bool = true;
				_plus_enum.radio_back_time.countdown_ms(300);
#endif

				_plus_enum.state = ENUM_STATE_DISABLED;	// Jsem zakazany Device (ale short ID si necham pridelene)
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 29\n", print_itf(*_my_itf));
				return;
			}

			// Uz jsem v minulosti has dostal a je jiny nez ten, co ted prisel?
			if((_base->get_yoda_hash() != 0) && (_base->get_yoda_hash() != incomming_data->item.yoda_hash)){
				PROT_PLUS_ENUM_INFO("[PLUS][%s][E][DEV]    >>> ENUMERACE ZAKAZANA - neplatny hash (my=0x%08X, received=0x%08X)\n", print_itf(*_my_itf), _base->get_yoda_hash(), incomming_data->item.yoda_hash);
				return;		// Koncim, ptz nechci byt preenumerovan jinym Yodou.
			}

			// Enumerace povolena, ulozim si hash Yody, ktery me enumeroval.
			_base->set_yoda_hash(incomming_data->item.yoda_hash);


			// Pripravim data k odeslani - enumerace povolena.
			strncpy((char *)_transaction_enum.item.full_id, (char *)incomming_data->item.full_id, FULL_ID_LENGTH + 1);
			_transaction_enum.item.short_id = incomming_data->item.short_id;
			_transaction_enum.item.step = ID_EXCHANGE_STEP_3;
			_transaction_enum.item.type = ENUM_PCKT_TYPE_EN;

			// Vyplnim HLAVICKU PLUS vrstvy.
			_transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			_transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			_transaction_enum.item.head.item.bCRC = 0x53;	// todo doplnit crc

			// Odeslu to do Yody zpatky.
			if(_core->plus_core_scheduler_add(_transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, SHORT_ID_YODA, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
				break;
			}
			break;
#endif


#if defined(TARGET_BYZANCE_YODAG2)
		// Vykonava YODA: Device poslal do Yody full + short ID na kontrolu.
		case ID_EXCHANGE_STEP_3:
			PROT_PLUS_ENUM_INFO("\n[PLUS][%s][E] ID_EXCHANGE_STEP_3\n", print_itf(*_my_itf));

			// Pokud se Full ID lisi, je to chyba.
			if(strncmp((char *) incomming_data->item.full_id, (char *) _plus_enum.full_id, FULL_ID_LENGTH) != 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] Nesedi overovane full ID, zahazuju data.\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][DEV] get=%s, expect=%s\n", print_itf(*_my_itf), incomming_data->item.full_id, _plus_enum.full_id);
				_plus_enum.state = ENUM_STATE_FINISHED;
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 30\n", print_itf(*_my_itf));
				return;
			}

			PROT_PLUS_ENUM_DEBUG("[PLUS][%s][E][YODA] Yoda zpetne prijal full + short ID=0x%0X.\n", print_itf(*_my_itf), (int16_t)incomming_data->item.short_id);


			// Pripravim si pckt pro odeslani zpatky
			memcpy(_transaction_enum.item.full_id, _plus_enum.full_id, FULL_ID_LENGTH + 1);	// Nakopiruju Full ID
			_transaction_enum.item.step = ID_EXCHANGE_STEP_4;		// Jde o DRUHY krok enumerace.
			_transaction_enum.item.short_id = _plus_enum.short_id;	// Zapisu prirazeno short id
			_transaction_enum.item.type = ENUM_PCKT_TYPE_EN;

			// Vyplnim HLAVICKU PLUS vrstvy.
			_transaction_enum.item.head.item.bType = PLUS_TYPE_ENUM;
			_transaction_enum.item.head.item.bLen = sizeof(EnumTransactionStructTypeDef);
			_transaction_enum.item.head.item.bCRC = 0x54;	// todo doplnit crc

			// Odeslu to do Device zpatky.
			if(_core->plus_core_scheduler_add(_transaction_enum.all, sizeof(EnumTransactionStructTypeDef), PLUS_TYPE_ENUM, incomming_data->item.short_id, true, true) < 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
				break;
			}
			break;
#endif


#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Vykonava Device: Yoda mu poslal ukoncovaci zpravu.
		case ID_EXCHANGE_STEP_4:
			PROT_PLUS_ENUM_INFO("\n[PLUS][%s][E] ID_EXCHANGE_STEP_4\n", print_itf(*_my_itf));
			get_full_id(pole);			// Ziskam svoje full ID.

			// Pokud se Full ID lisi, je to chyba.
			if(strncmp((char *) incomming_data->item.full_id, pole, FULL_ID_LENGTH) != 0){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] STEP_4: Nesedi overovane full ID, zahazuju data.\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] STEP_4: get=%s, expect=%s\n", print_itf(*_my_itf), incomming_data->item.full_id, pole);
				_plus_enum.state = ENUM_STATE_FAILED;
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 31\n", print_itf(*_my_itf));
				return;
			}

			if(incomming_data->item.short_id != _base->get_my_short_id()){
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] STEP_4: Nesedi overovane short ID.\n", print_itf(*_my_itf));
				PROT_PLUS_ENUM_ERROR("[PLUS][%s][E][DEV] STEP_4: get=0x%03X, expect=0x%03X\n", print_itf(*_my_itf), incomming_data->item.short_id, _base->get_my_short_id());
				_plus_enum.state = ENUM_STATE_FAILED;
				//_core->plus_all.state = PLUS_STATE_READY;
				//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 32\n", print_itf(*_my_itf));
				return;
			}

			PROT_PLUS_ENUM_INFO("[PLUS][%s][E]xxxxxxxxxxxxxxxxxxxxxxxxx\n", print_itf(*_my_itf));
			PROT_PLUS_ENUM_INFO("[PLUS][%s][E] Exchange ID FINISHED, DEVICE NEW SHORT ID=0x%03X\n", print_itf(*_my_itf),  _base->get_my_short_id());
			PROT_PLUS_ENUM_INFO("[PLUS][%s][E] YODA_HASH=0x%08X\n", print_itf(*_my_itf), _base->get_yoda_hash());
			PROT_PLUS_ENUM_INFO("[PLUS][%s][E]    >>> ENUEMRACE USPESNE UKONCENA.\n", print_itf(*_my_itf));
			PROT_PLUS_ENUM_INFO("[PLUS][%s][E]xxxxxxxxxxxxxxxxxxxxxxxxx\n", print_itf(*_my_itf));

			_base->set_my_state(DEV_STATE_ENUMERATED);
			if(_sender_callback_connection_change){
				_sender_callback_connection_change.call(_base->get_my_short_id());
			}
			_plus_enum.state = ENUM_STATE_FINISHED;

			// Zhasnu lEDku
			LedModule::set(LED_ID_RED, 0);


			//_core->plus_all.state = PLUS_STATE_READY;
			//PROT_PLUS_ENUM_TRACE("[PLUS][%s] >>> READY 33\n", print_itf(*_my_itf));
			break;
#endif
		default:
			PROT_PLUS_ENUM_ERROR("[PLUS][%s][E] ERROR - unknown step\n\n", print_itf(*_my_itf));
			break;
		}
	}


// todo fakt se to pouziva nekde?

#if defined(TARGET_BYZANCE_WRLSKITG2)
	/*
	 * Vraci cas posledniho zacatku enumerace.
	 */
	uint32_t ProtocolPlusEnum::get_enum_repeat_time(void){
		// PROT_PLUS_ENUM_TRACE("[PLUS] get_enum_repeat_time\n");
		return _plus_enum.failed_timeout;
	}

	void ProtocolPlusEnum::set_enum_repeat_time(uint32_t ii){
		// PROT_PLUS_ENUM_TRACE("[PLUS] set_enum_repeat_time\n");
		_plus_enum.failed_timeout = ii;
	}
#endif




	void ProtocolPlusEnum::restart_enumeration(void){
		_plus_enum.state = ENUM_STATE_STARTUP;
	}

	ENUM_STATE ProtocolPlusEnum::getEnumState() const{
		return _plus_enum.state;
	}

