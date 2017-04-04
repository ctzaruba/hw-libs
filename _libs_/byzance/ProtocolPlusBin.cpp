/*
 * ProtocolPlusBin.cpp
 *
 *  Created on: 31. 3. 2017
 *      Author: Viktor
 */



#include "ProtocolPlusCore.h"
#include "ProtocolPlusBin.h"
#include "byzance_debug.h"




	ProtocolPlusBin::ProtocolPlusBin(ProtocolBase * base, ProtocolPlusCore * core){
		_base = base;
		_core = core;
		_my_itf = _base->get_my_itf();

		_plus_bin.block_cntr = 0;
		_plus_bin.state = BIN_STATE_NONE;
	}


	void ProtocolPlusBin::plus_bin_attach_wd(Watchdog * wd){
		if(wd == NULL){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Constructor: Wd NULL.\n", print_itf(*_my_itf));
		}
		_wd = wd;
	}



	/**
	 * Odesle binarku o dane delce a danem typu na urcene Short ID.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t ProtocolPlusBin::send_bin(uint32_t binary_len, int16_t short_id, BIN_TYPE binary_type){
		PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] send_bin\n", print_itf(*_my_itf));

		_plus_bin.block_cntr = 0;			// Hned na zacatku. Predchozi prenos binarky a tedka obsazena sbernice by vyustilo
		_plus_bin.y.block_err_cntr = 0; 	// ve status_update = 100%.
		_plus_bin.state_procenta = false;


		if(_plus_bin.state != BIN_STATE_NONE){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Return - obsazeno\n", print_itf(*_my_itf));
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] bin_state=%d\n", print_itf(*_my_itf), _plus_bin.state);
			return 1;
		}


		_plus_bin.state = BIN_STATE_START;
		_plus_bin.type = binary_type;
		_plus_bin.y.len = binary_len;
		_plus_bin.y.send_short_id = short_id;
		return 0;
	}


	uint32_t ProtocolPlusBin::get_update_status(void){
		uint32_t block_cnt = bin_block_cnt(_plus_bin.y.len);
		PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] get_update_status: bin_block_cnt=%d\n", print_itf(*_my_itf), block_cnt);

		// Pro nulovou vratim nulu (ptz bych dale delil nulou).
		if(block_cnt == 0){
			return 0;
		}

		uint32_t temp = ((_plus_bin.block_cntr + 1) * 100) / block_cnt;

		if((temp == 100) && (_plus_bin.state_procenta == false)){
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] bin_state_procenta == false: nesmim dat 100, dam 99\n", print_itf(*_my_itf));
			return 99;
		}

		PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] get_update_status: finished %d/100\n", print_itf(*_my_itf), temp);
		return temp;
	}
#endif




	void ProtocolPlusBin::state_machine(void){
#if defined(TARGET_BYZANCE_YODAG2)
		if(_plus_bin.state == BIN_STATE_NONE){
			return;
		}

		// Uvodni/startovaci faze prenosu binarky na Device.
		if(_plus_bin.state == BIN_STATE_START){
			_plus_bin.state = BIN_STATE_ERASE;
			_plus_bin.timeout_main.countdown_ms(PROT_PLUS_BIN_TIMEOUT_MAIN);
			_plus_bin.y.timeout_erase.countdown_ms(PROT_PLUS_BIN_TIMEOUT_ERASE);
			_plus_bin.y.wait_for_base = false;
			_plus_bin.block_cntr = 0;			// Odesilam od prvniho bloku.
			_plus_bin.y.block_err_cntr = 0;		// Zacinam presnos snula chybami.
			_plus_bin.y.block_size = PROT_PLUS_BIN_BLOCK_LEN;
		}

		// Faza mazani FLASh pameti na Device, Yoda se pravidelne dotazuje v jakem stavu mazani je.
		if(_plus_bin.state == BIN_STATE_ERASE){
			if(_plus_bin.y.timeout_erase.expired()){
				PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Send erase command to device.\n", print_itf(*_my_itf));
				_plus_bin.y.timeout_erase.countdown_ms(PROT_PLUS_BIN_TIMEOUT_ERASE);	// Obnovim citani.

				// Naplnim transfer strukturu
				_transaction_bin.item.cntr  = 0;

				_transaction_bin.item.type  = _plus_bin.type;
				_transaction_bin.item.len   = _plus_bin.y.len;
				_transaction_bin.item.phase = BIN_PHASE_ERASE;

				// Vyplnim HLAVICKU PLUS vrstvy.
				_transaction_bin.item.head.item.bType = PLUS_TYPE_BIN;
				_transaction_bin.item.head.item.bLen = sizeof(BinTransactionStructTypeDef) - PROT_PLUS_BIN_BLOCK_LEN ;	// Poslu vsechno, jen datovou cas vynecham (je prazdna)
				_transaction_bin.item.head.item.bCRC = 0x11;	// todo doplnit crc

				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] item.len=%d, head.item.bLen=%d\n", print_itf(*_my_itf), _transaction_bin.item.len, _transaction_bin.item.head.item.bLen);

				// Odeslu to ven z Yody
				if(_core->plus_core_scheduler_add(_transaction_bin.all, _transaction_bin.item.head.item.bLen, PLUS_TYPE_BIN, _plus_bin.y.send_short_id, PROT_PLUS_BIN_REPEAT, true, true) < 0){
					PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
					return;
				}
			}
		}


		// Faze vlastniho prenosu binarky na Device
		if(_plus_bin.state == BIN_STATE_PROGRESS){
			// Odeslal jsem balicek binarky a cekam az mi BASE vrstva rekne, ze byl dorucen.
			if(_plus_bin.y.wait_for_base){
				return;	// Prozatim cekam.
			}
			_plus_bin.y.wait_for_base = true;

			/*if(_plus_bin.y.block_err_cntr > PROT_PLUS_BIN_REPEAT){
				binary_transfer_tx_failed();
				return;
			}*/

			PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Sending binary block %d/%d\n", print_itf(*_my_itf), _plus_bin.block_cntr, bin_block_cnt(_plus_bin.y.len) - 1);
			uint32_t bin_offset = _plus_bin.y.block_size * _plus_bin.block_cntr;
			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] offset=%d, cntr=%d\n", print_itf(*_my_itf), bin_offset, _plus_bin.block_cntr);

			// Nactu blok binarky z externi flashky
			_ext_mem->read_data(EXTPART_BUFFER, bin_offset, _transaction_bin.item.data, _plus_bin.y.block_size);

			// Naplnim transfer strukturu
			_transaction_bin.item.cntr  = _plus_bin.block_cntr;
			_transaction_bin.item.type  = _plus_bin.type;
			_transaction_bin.item.len   = _plus_bin.y.len;
			_transaction_bin.item.phase = BIN_PHASE_UPLOAD;

			// Vyplnim HLAVICKU PLUS vrstvy.
			_transaction_bin.item.head.item.bType = PLUS_TYPE_BIN;
			_transaction_bin.item.head.item.bLen = sizeof(BinTransactionStructTypeDef);	// Delka = cista data + overhead plus vrstvy
			_transaction_bin.item.head.item.bCRC = 0x11;	// todo doplnit crc

			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] YYY: item.len=%d, head.item.bLen=%d\n", print_itf(*_my_itf), _transaction_bin.item.len, _transaction_bin.item.head.item.bLen);

			// Odeslu to ven z Yody
			if(_core->plus_core_scheduler_add(_transaction_bin.all, _transaction_bin.item.head.item.bLen, PLUS_TYPE_BIN, _plus_bin.y.send_short_id, PROT_PLUS_BIN_REPEAT, true, true) < 0){
				PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
				return;
			}

			// Pokud je to posledni blok, ukoncim prenos.
			if((_plus_bin.block_cntr + 1) == bin_block_cnt(_plus_bin.y.len)){
				PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Sending last binary transaction.\n", print_itf(*_my_itf));
				_plus_bin.state = BIN_STATE_LAST;
			}
		}
#endif


#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		// Proces mazani FLASH pameti na Device
		if(_plus_bin.state == BIN_STATE_ERASE){

			//
			PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] bin_state_machine BIN_STATE_ERASE\n", print_itf(*_my_itf));
			_plus_bin.timeout_main.countdown_ms(PROT_PLUS_BIN_TIMEOUT_MAIN);
			_wd->service();

			uint32_t erase_start = INTPART_BACKUP + _plus_bin.d.page_erased * INTMEM_DEVICE_PAGE_SIZE;
			_plus_bin.d.page_erased++;
			uint32_t erase_end = INTPART_BACKUP + _plus_bin.d.page_erased * INTMEM_DEVICE_PAGE_SIZE;

			PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] FLASH erase_start/end 0x%08X/0x%08X (pages %d/%d)\n", print_itf(*_my_itf), erase_start, erase_end, _plus_bin.d.page_erased, INTMEM_SIZEOF_BACKUP/INTMEM_DEVICE_PAGE_SIZE);

			// Projedu cely prostor pro backup binarku a mazu jednotlive stranky.
			if(_plus_bin.d.page_erased < INTMEM_SIZEOF_BACKUP/INTMEM_DEVICE_PAGE_SIZE){
				uint8_t ret = 0;	 // TODO pridat se realne mazani _int_mem->erase(erase_start, erase_end);

				// Kdyz doslo k chybe, vypisu chybu.
				if(ret != 0){
					PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] _int_mem->erase() error=%d\n", ret);
					PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] erase_start/end 0x%08X/0x%08X (pages %d/%d)\n", print_itf(*_my_itf), erase_start, erase_end, _plus_bin.d.page_erased, INTMEM_SIZEOF_BACKUP/INTMEM_DEVICE_PAGE_SIZE);
					Thread::wait(10);
				}
			}else{
				PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] BIN_STATE_ERASE -> BIN_STATE_FLASH_CLEANED\n", print_itf(*_my_itf));
				PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] FLASH erased successfully.\n", print_itf(*_my_itf));
				_plus_bin.state = BIN_STATE_FLASH_CLEANED;
			}

		}
#endif

		// Kontrola vyprseni timeoutu (zaseknuti prenosu) na strane Device i Yody.
		if((_plus_bin.state == BIN_STATE_ERASE) || (_plus_bin.state == BIN_STATE_PROGRESS) || (_plus_bin.state == BIN_STATE_LAST) || (_plus_bin.state == BIN_STATE_FLASH_CLEANED) || (_plus_bin.state == BIN_STATE_FLASH_CLEANED_SEND)){
			if(_plus_bin.timeout_main.expired()){
				PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] timeout\n", print_itf(*_my_itf));
#if defined(TARGET_BYZANCE_YODAG2)
					plus_bin_handler_tx_failed();		// Konec VYSILANI. Neukoncim to cele, ale zopakuju dalsi pokus.
#endif
#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
					binary_transfer_rx_failed();		// Konec PRIJMU.
#endif
			}
#if defined(TARGET_BYZANCE_YODAG2)
			if(_plus_bin.y.block_err_cntr > PROT_PLUS_BIN_REPEAT){
				binary_transfer_tx_failed();
				return;
			}
#endif
		}

	}


	/**
	 * Dokonceni vysilani jedne transakce z prenosu binarky (tj. prenos jednoho balicku binarky se dokoncil).
	 */
	void ProtocolPlusBin::plus_bin_handler_tx_finished(const Transaction_TX_t * tx_data){
		PROT_PLUS_BIN_TRACE("[PLUS][%s][B] Tx finished\n", print_itf(*_my_itf));
		ServiceTransactionStructTypeDef * beacon_data = (ServiceTransactionStructTypeDef *) tx_data->data;

		PROT_PLUS_BIN_INFO("[PLUS][%s][B] address=0x%08X\n", print_itf(*_my_itf), beacon_data->item.address);



#if defined(TARGET_BYZANCE_YODAG2)
		// Do Yody prislo potvrzeni na posledni odeslany balik dat binarky.
		if(_plus_bin.state == BIN_STATE_LAST){
			PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Unblock 100\% progress in binary transfer.\n", print_itf(*_my_itf));
			Thread::wait(25);	// 1302217: wait() 200 ok, 25 ok, 5 ok


			// Zavolam callback o konci prenosu binarky z Yody.
			if(_plus_bin_callback_bin_tx_end){
				_plus_bin_callback_bin_tx_end.call(true, _plus_bin.type);
			}

			_plus_bin.state_procenta = true;
			_plus_bin.state = BIN_STATE_NONE;

		// Dokoncil se jiny nez posledni balicek prenosu binarky, pokracuju s dalsim balickem.
		}else if(_plus_bin.state == BIN_STATE_PROGRESS){
			PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Send binary block %d successfully, next %d.\n", print_itf(*_my_itf), _plus_bin.block_cntr, _plus_bin.block_cntr + 1);
			_plus_bin.block_cntr++;					// Prejdi na dalsi balicek.
			_plus_bin.y.block_err_cntr = 0;			// Smazu si pocitadlo chyb - pocitam individualne pro kazdy balicek zvlast.
			_plus_bin.y.wait_for_base = false;		// Base vrstva dokoncila prenos balicku, PLUSko muze zacit s dalsim balickem.
			_plus_bin.timeout_main.countdown_ms(PROT_PLUS_BIN_TIMEOUT_MAIN);	// Aktualizace timeoutu.
		}
#endif
#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		if(_plus_bin.state == BIN_STATE_FLASH_CLEANED_SEND){
			PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] FLASH erased, waiting for binary transaction.\n", print_itf(*_my_itf));
		}
#endif
	}



	/**
	 * Dokonceni prijmu jedne transakce z prenosu binarky (tj. prenos jednoho balicku binarky se dokoncil).
	 */
	void ProtocolPlusBin::plus_bin_handler_rx_finished(Transaction_RX_t * rx_data){

		PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Rx finished\n", print_itf(*_my_itf));;

		BinTransactionStructTypeDef * bin_data = (BinTransactionStructTypeDef *) rx_data->data;



#if defined(TARGET_BYZANCE_YODAG2)
		/*if((plus_bin.state == BIN_STATE_ERASE) && (bin_struct->item.phase == BIN_PHASE_CLEANED)){
			PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] BIN_STATE_ERASE -> BIN_STATE_PROGRESS\n", print_itf(*_my_itf));
			PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Binary transaction started.\n", print_itf(*_my_itf));
			plus_bin.state = BIN_STATE_PROGRESS;
			_plus_bin.timeout =_timer->read_ms();
		}*/

		if(bin_data->item.phase == BIN_STATE_FLASH_CLEANED_SEND){
			PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Device FLASH erased, binary transaction started.\n", print_itf(*_my_itf));
			_plus_bin.timeout_main.countdown_ms(PROT_PLUS_BIN_TIMEOUT_MAIN);
			//_core->plus_all.state = BIN_STATE_PROGRESS;	// fixme 31032017
			_plus_bin.state = BIN_STATE_PROGRESS;
		}
#endif


#if  defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
		uint32_t arrived_data_len = PROT_PLUS_BIN_BLOCK_LEN;	// Zajima me velikost jen dat. casti, ne cele bin transakce vcetne hlavicky. // rx_data->item.bLen;

		// Podle faze procesu prenosu bianrky delam ruzne veci
		switch(bin_data->item.phase){
			case BIN_PHASE_ERASE:
				PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] BIN_PHASE_ERASE\n", print_itf(*_my_itf));

				// Kdyz NEzpracovavam vymazavani pameti, zacnu.
				if((_plus_bin.state != BIN_STATE_ERASE) && (_plus_bin.state != BIN_STATE_FLASH_CLEANED)){
					PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] -> BIN_STATE_ERASE\n", print_itf(*_my_itf));

					// Zavolam callback o zacatku prenosu binarky na Device.
					if(_plus_bin_callback_bin_rx_start){
						_plus_bin_callback_bin_rx_start.call();
					}

					// Nastavim si pocatecni hodnoty.
					_plus_bin.state = BIN_STATE_ERASE;
					_plus_bin.type = (BIN_TYPE) bin_data->item.type;
					_plus_bin.d.page_erased = 0;
					break;
				}

				// Kdyz zpracovavam vymazavani pameti, odpodam takto.
				if(_plus_bin.state == BIN_STATE_ERASE){
					__NOP();
				}

				// Mazani pameti ukonceno
				if(_plus_bin.state == BIN_STATE_FLASH_CLEANED){
					PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] BIN_STATE_FLASH_CLEANED - budu chtit posilat konec mazani\n", print_itf(*_my_itf));
					_transaction_bin.item.cntr  = 0;
					_transaction_bin.item.len   = 0;
					_transaction_bin.item.type  = 0;
					_transaction_bin.item.phase = BIN_STATE_FLASH_CLEANED_SEND;

					// Vyplnim HLAVICKU PLUS vrstvy.
					_transaction_bin.item.head.item.bType = PLUS_TYPE_BIN;
					_transaction_bin.item.head.item.bLen = sizeof(BinTransactionStructTypeDef) - PROT_PLUS_BIN_BLOCK_LEN ;	// Poslu vsechno, jen datovou cas vynecham (je prazdna)
					_transaction_bin.item.head.item.bCRC = 0x11;	// todo doplnit crc

					// Odeslu to ven z Yody
					if(_core->plus_core_scheduler_add(_transaction_bin.all, _transaction_bin.item.head.item.bLen, PLUS_TYPE_BIN, SHORT_ID_YODA, PROT_PLUS_BIN_REPEAT, true, true) < 0){
						PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Add to transaction scheduler failed.\n", print_itf(*_my_itf));
						break;
					}
						PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] konec mazani uspesne zarazen k odeslani\n", print_itf(*_my_itf));
					_plus_bin.state = BIN_STATE_FLASH_CLEANED_SEND;

					break;
				}
				break;

			case BIN_PHASE_UPLOAD:
				// Aktualizace casu.
				_plus_bin.timeout_main.countdown_ms(PROT_PLUS_BIN_TIMEOUT_MAIN);

				// Zacinam prenos binarky, toto je prijem PRVNIHO baliku dat.
				if(bin_data->item.cntr == 0){
					_plus_bin.state = BIN_STATE_PROGRESS;
					//_core->plus_all.state = PLUS_STATE_BUSY_RX;
					//PROT_PLUS_BIN_TRACE("[PLUS][%s] >>> RX 34\n", print_itf(*_my_itf));
					_plus_bin.d.offset = 0;
					_plus_bin.block_cntr = -1;


				// Prenos prvniho baliku to neni, tzn prenos binarky uz musel zacit drive a pokud
				// nejsem ve stavu BIN_STATE_PROGRESS, pak baliky s jinym cislem neprijmu.
				}else if(_plus_bin.state != BIN_STATE_PROGRESS){
					PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Not in progress (state=%d, cntr=%d).", print_itf(*_my_itf), _plus_bin.state, bin_data->item.cntr);
					return;
				}
				PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Bin offset=%d, type=%d, item.len=%d, head.item.bLen=%d\n", print_itf(*_my_itf), _plus_bin.d.offset, bin_data->item.type, bin_data->item.len, bin_data->item.head.item.bLen);
				PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Bin transaction part=%d/%d\n", print_itf(*_my_itf), bin_data->item.cntr, bin_block_cnt(bin_data->item.len) - 1);


				// Kontrola cisla baliku dat, poznamenani si noveho.
				if(bin_data->item.cntr == _plus_bin.block_cntr + 1){
					_plus_bin.block_cntr = bin_data->item.cntr;
				}else{
					PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Invalid transaction number (%d!=dd)\n.", print_itf(*_my_itf), bin_data->item.cntr, _plus_bin.block_cntr + 1);
					return;
				}


				PROT_PLUS_BIN_DEBUG("[PLUS][%s][BIN] adress=0x%08X, offset=0x%08X\n", print_itf(*_my_itf), INTPART_BACKUP, _plus_bin.d.offset);
				char pom = 0;//	fixme odkomentovat_int_mem->write_data(INTPART_BACKUP, _plus_bin.d.offset, bin_struct->item.data, arrived_data_len, false);


				// Prevezmu data a nakopiruju si je do bufferu.
				_plus_bin.d.offset += arrived_data_len;


				// Pokud je to POSLEDNI blok, USPESNE ukoncim prenos a zavolam na DEVICE callback.
				// Callback o uspesnem ukonceni prenosu binarky na Yodovi neni potreba, ptz Homer se pta pravidelne na progress.
				if((bin_data->item.cntr + 1) == bin_block_cnt(bin_data->item.len)){
					PROT_PLUS_BIN_INFO("[PLUS][%s][BIN] Last binary transaction received.\n", print_itf(*_my_itf));
					BIN_TYPE bin_type = (BIN_TYPE) bin_data->item.type;
					uint32_t bin_len = (uint32_t) bin_data->item.len;


					/*
					 * ULOZI INFORMACE O CERSTVE PRIJATE BINARCE
					 */
					/*
					 * todo: tady by se vubec binarka nemela vyrabet a mel by se predat primo pointer na strukturu bin_backup
					 */
					// struct represents backup firmware
					struct_binary bin_backup;
					// set to default
					defaults_struct_bin(&bin_backup);

					// save size to struct
					bin_backup.size = bin_len;
					/*
					 * TODO: REST OF PARAMETERS!!!
					 */


					PROT_PLUS_BIN_TRACE("[PLUS][%s][BIN] Binary transfer finished: %d, %dB\n",  print_itf(*_my_itf), bin_type, bin_len);
					if(_plus_bin_callback_bin_rx_end){
						Thread::wait(50);
						_plus_bin_callback_bin_rx_end.call(true, bin_type);
					}
					_plus_bin.state = BIN_STATE_NONE;
					//_core->plus_all.state = PLUS_STATE_READY;	// Na device obsazenost konci poslednim prihmutym balikem dat.
					//PROT_PLUS_BIN_TRACE("[PLUS][%s] >>> READY 35\n", print_itf(*_my_itf));
				}
				break;
		}
#endif
	}



	/**
	 * Prenos balicku (transakce) binarky se nevydaril, ale bin_state_machine() PLUSka si to osefuje sam.
	 * Base vrstva dokoncila prenos balicku, sice s chybou, ale bin_block_cntr neinkrementuju a
	 * proto se posle zase stejny balicek.
	 */
	void ProtocolPlusBin::plus_bin_handler_tx_failed(void){
#if defined(TARGET_BYZANCE_YODAG2)
		PROT_PLUS_BIN_WARNING("[PLUS][%s][BIN] bin trasaction failed (%d/%d)\n", print_itf(*_my_itf), _plus_bin.y.block_err_cntr, PROT_PLUS_BIN_REPEAT);
		_plus_bin.y.wait_for_base = false;
		_plus_bin.y.block_err_cntr++;					// Inkrementuju si pocitadlo chyb.
		_plus_bin.timeout_main.countdown_ms(PROT_PLUS_BIN_TIMEOUT_MAIN);		// Aktualizuju si timeout.
#endif
	}




	/**
	 * Funkce volana odesilatelem binarky (= Yoda) pri selhani prenosu.
	 * Tzn. az po vycerpani vsech pokusu o poslani daneho balicku.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	void ProtocolPlusBin::binary_transfer_tx_failed(void){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Binary transfer failed.\n", print_itf(*_my_itf));
		/*if(_sender_callback_bin_tx_failed){
			_sender_callback_bin_tx_failed.call(_plus_bin.y.len, _plus_bin.y.send_short_id, _plus_bin.y.type);
		}*/

		if(_plus_bin_callback_bin_tx_end){
			_plus_bin_callback_bin_tx_end.call(false, _plus_bin.type);
		}

		_plus_bin.block_cntr = 0;				// Pcoitadlo balicku vynuluju (mozna to delalo problem pri initu dalsiho prenosu).
		_plus_bin.state = BIN_STATE_NONE;		// Prenos binarky se cel yukoncuje.
	}
#endif


	/**
	 * Funkce volana prijemce binarky (= Device) pri selhani prenosu.
	 */
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)
	void ProtocolPlusBin::binary_transfer_rx_failed(void){
		PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] Prijem binarky selhal.\n", print_itf(*_my_itf));

		char pom;

		// struct represents backup firmware
		struct_binary bin_backup;

		// set to default
		defaults_struct_bin(&bin_backup);

		pom = _int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));
		if(pom != HAL_OK){
			PROT_PLUS_BIN_ERROR("[PLUS][%s][BIN] FLASH B error = %d.\n", print_itf(*_my_itf), pom);
		}

		_plus_bin.block_cntr = 0;
		_plus_bin.state = BIN_STATE_NONE;

		if(_plus_bin_callback_bin_rx_end){
			_plus_bin_callback_bin_rx_end.call(false, _plus_bin.type);
		}

		//_core->plus_all.state = PLUS_STATE_READY;
		//PROT_PLUS_BIN_TRACE("[PLUS][%s] >>> READY 37\n", print_itf(*_my_itf));
	}
#endif




	/**
	 * Ze zadane delky binarky [B] spocita, na kolik transakci se musi rozdelit.
	 */
	uint16_t ProtocolPlusBin::bin_block_cnt(uint32_t bin_len){
		uint16_t pom = bin_len/PROT_PLUS_BIN_BLOCK_LEN;
		if(bin_len !=  pom * PROT_PLUS_BIN_BLOCK_LEN){
			pom++;
		}
		return pom;
	}


	inline BIN_STATE ProtocolPlusBin::get_bin_state() const {
		return _plus_bin.state;
	}




