//#include "ProtocolBase.h"
#include "ProtocolPckt.h"
#include "ProtocolBase.h"
#include "ProtocolDefinitions.h"

ProtocolBase::ProtocolBase(ProtocolDriverBase * driver, ItfEnum_TypeDef my_itf){

	PROT_BASE_TRACE("[BASE][%s]constructor\n", my_itf);

	_driver	= driver;
	_my_itf = my_itf;

	PROT_BASE_TRACE("[BASE][%s] interface set to %d\n", print_itf());

	_transaction_rx.picked_up = PICKED_UP_STATES_EMPTY;
	_transaction_tx.waiting_for_ack	= false;
	_state = BASE_STATE_READY;

	_transaction_rx.pid_current		= -1;
	_transaction_rx.pid_expected	= 0;

	//_transaction_manager.do_shorter_wait = false;

	_monitor_radio_cntr = 0;

	// Seed pro generator random cisel.
	srand(get_chip_seed());

	// Zkontroluju, jestli je datova struktura pcktu velikostne stejna, jako definuje PCKT_SIZE_ALL
	if(sizeof(BasePcktUnionTypeDef) != PCKT_SIZE_ALL){
		PROT_BASE_ERROR("[BASE][%s] invalid pckt size.\n", print_itf());
	}

	// sem bude kód skákat při přijetí nového packetu
	_driver->attach_data_ready(this, &ProtocolBase::driver_data_ready);

};

/*
 * RX CALLBACK from _driver pickup
 */
void ProtocolBase::driver_data_ready(void){

	BasePcktUnionTypeDef packet;
	_driver->rcvd_packet(packet.all, sizeof(packet));

	// buffer is full -> loosing data + overflow callback
	if(_cb.full()){
		if(_base_callback_overflow){
			_base_callback_overflow.call();
		}
	}
	_cb.push(packet);

}

/**
 * Hlavni stavova masina low lvl vrstvy protokolu.
 */
void ProtocolBase::state_machine(void){

	// vypršel čas na TX transakci, bude ukončena
	if(_state==BASE_STATE_BUSY_TX){

		// vypršel čas na čtení
		if(_transaction_tx.countdown_trans.expired()){

			PROT_BASE_ERROR("[BASE][%s] state_machine: transaction tid = %d TX time expired\n", print_itf(), _transaction_tx.tid);
			if(_base_callback_tx_failed){
				_base_callback_tx_failed.call(&_transaction_tx);
			}

			_state = BASE_STATE_READY;							// Prechazim do klidoveho stavu.
			//_transaction_manager.transaction_rx.picked_up = PICKED_UP_STATES_EMPTY;	// Prenos selhal, data v buffer zneplatnim.
		}

		// Pokud cekam na ACK, neodesilam dalsi pckty.
		if((_transaction_tx.waiting_for_ack)){

			// čekal jsem na přijetí ACK a nikdy jsem se nedočkal
			if(_transaction_tx.countdown_ack.expired()){

				PROT_BASE_WARNING("[BASE][%s]state_machine: ACK timeout (%d ms). \n", print_itf(), TIMEOUT_ACK);

				// ukončím čekání na ACK
				_transaction_tx.waiting_for_ack = false;

			}

		// jsem ve stavu vysílání, ale nečekám na ACK
		} else {
			handle_tx_data();
		}
	}

	/*
	 * ZRACOVAVANI RX PACKETU
	 */

	if(_state==BASE_STATE_BUSY_RX){

		// vypršel čas na přijetí rozdělané transakce
		if(_transaction_rx.countdown_trans.expired()){
			PROT_BASE_ERROR("[BASE][%s] state_machine: transaction tid = %d RX time expired\n", print_itf(), _transaction_rx.tid);
			_state = BASE_STATE_READY;
		}

		// byla přijata a serializována celá nová RX transakce, ale nebyla vyzvednuta vyšší vrstvou
		// nebudu zpracovávat další příchozí data z bufferu
		if (_transaction_rx.picked_up == PICKED_UP_STATES_DATA_PREPARED){
			PROT_BASE_ERROR("[BASE][%s]state_machine: previous transaction not collected by higher layer\n", print_itf());
			return;
		}
	}

	// čeknu příchozí buffer, jestli v něm něco je a případně na to mrknu
	if(!_cb.empty()){

		BasePcktUnionTypeDef rx_pckt;
		int rc = 0;

		PROT_BASE_DEBUG("[BASE][%s] state_machine: data in buffer detected\n", print_itf());

		// vyndám packet z bufferu;
		// je jisté, že tam nějaký je, když o pár řádků nahoře jsem se ptal na cb.empty
		_cb.pop(rx_pckt);

		// zobrazim
		show_packet(&rx_pckt);

		// zjistim, co je zac
		rc = analyze_packet(&rx_pckt);

		// je to ACK
		if(rc==1){

			handle_ack(&rx_pckt);

		// jsou to data
		} else if(rc==2){

			// čekne příchozí zprávy, jestli náhodou něco nemám k čtení
			// 1 - bude se odesílat Ack
			// <0 CHYBA
			rc = handle_rx_data(&rx_pckt);
			if(rc==1){
				send_ack(&rx_pckt);
			} else {
				PROT_BASE_WARNING("[BASE][%s] state_machine: ACK will be not sent\n", print_itf());
			}
		} else {
			PROT_BASE_DEBUG("[BASE][%s] state_machine: unknown packet discarded\n", print_itf());
		}

	}
}

/*
 * @return -1: ack not expected
 * @return 1 - ACK handled
 * @return 2 -
 */
void ProtocolBase::handle_ack(BasePcktUnionTypeDef *p){

	// Muze to byt sice muj pckt, ale patri do teto transakce? Neni to neco zbloudileho?
	// todo: TID by mel byt overen uz drive, zkontrolovat a smazat
	if((_transaction_tx.tid != get_pckt_tid(p)) && (_transaction_tx.tid_previous != get_pckt_tid(p))){
		// REFUSED
		PROT_BASE_INFO("[BASE][%s][RX] ACK - Packet TID nesedi, zahazuji (get=%03d, expected=%03d, last=%03d)\n", print_itf(), get_pckt_tid(p), _transaction_rx.tid, _transaction_tx.tid_previous);
		return;
	}

	PROT_BASE_INFO("[BASE][%s] rx: ACK  0x%02X<-%04d::%04d CONFIRMED (in %d ms)\n", print_itf(), p->pckt.bSrcID, p->pckt.tid, p->pckt.pid, TIMEOUT_ACK - _transaction_tx.countdown_ack.left_ms());

	_transaction_tx.pid_acked = p->pckt.pid;

	_transaction_tx.waiting_for_ack = false;

	return;

}

/*
 * Pošle odesílatelovi ACK na daný packet, pokud je vyžadován
 */

void ProtocolBase::send_ack(BasePcktUnionTypeDef *p){

	PROT_BASE_TRACE("[BASE][%s] send_ack: start\n", print_itf());

	// Poslu ACK, pokud je vyzadovano.
	if(p->pckt.bNeedAck){

		BasePcktUnionTypeDef ack_pckt;

		create_ack_pckt(&ack_pckt, _transaction_rx.src_short_id, _transaction_rx.pid_current, _transaction_rx.tid);

		if(_driver->send_pckt(ack_pckt.all, sizeof(ack_pckt), 100) < 0){
			PROT_BASE_INFO("[BASE][%s] ack:  ACK 0x%02X->%04d::%04d sent FAIL\n", print_itf(), ack_pckt.pckt.bDestID, ack_pckt.pckt.tid, ack_pckt.pckt.pid);
		} else {
			PROT_BASE_INFO("[BASE][%s] ack:  ACK 0x%02X->%04d::%04d sent OK\n", print_itf(), ack_pckt.pckt.bDestID, ack_pckt.pckt.tid, ack_pckt.pckt.pid);
		}

	} else {
		PROT_BASE_INFO("[BASE][%s] ack:  ACK 0x%02X->%04d::%04d not required\n", print_itf(), p->pckt.bSrcID, p->pckt.tid, p->pckt.pid);
	}

}

void ProtocolBase::show_packet(BasePcktUnionTypeDef *p){
	BYZANCE_UNUSED_ARG(p);
	PROT_BASE_TRACE("[BASE][%s] show_packet: (begin)\n", 			print_itf());
	PROT_BASE_TRACE("[BASE][%s] show_packet: - CRC=0x%02X\n",		print_itf(), p->pckt.bCRC);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - DestID=0x%03X\n",	print_itf(), p->pckt.bDestID);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - SrcID=0x%03X\n",		print_itf(), p->pckt.bSrcID);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - IsAck=%d\n",			print_itf(), p->pckt.bIsAck);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - NeedACK=%d\n",		print_itf(), p->pckt.bNeedAck);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - TransLen=%d\n",		print_itf(), p->pckt.bTransLen);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - PcktIndex=%03d\n",	print_itf(), p->pckt.pid);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - HopsCntr=%03d\n",	print_itf(), p->pckt.bHopsCntr);
	PROT_BASE_TRACE("[BASE][%s] show_packet: - TID=%d\n",			print_itf(), p->pckt.tid);
	PROT_BASE_TRACE("[BASE][%s] show_packet: (end)\n",				print_itf());
}

void ProtocolBase::set_my_short_id(int16_t id){
	//PROT_BASE_TRACE("[set_my_short_id]\n");
	_my_id = id;								// Prirazeni meho vlastniho Short ID.
}

int16_t ProtocolBase::get_my_short_id(void){
	PROT_BASE_TRACE("[BASE][%s] get_my_short_id\n", print_itf());
	return _my_id;
}

ItfEnum_TypeDef * ProtocolBase::get_my_itf(void){
	return  &_my_itf;
}

/**
 * Vraci true, kdyz bylo v danem okamziku mozne zacit vysilat. Jinak false.
 */
bool ProtocolBase::is_ready(void){
	return _driver->is_ready();
	//return true;	//return _driver->get_timeout()->expired_last_received_time(TIMEOUT_BUS_IDLE);
}

bool ProtocolBase::writeable(){
	if(_state != BASE_STATE_READY){
		//PROT_BASE_TRACE("[BASE][%s] writeable - not writeable (state = %d)\n", print_itf(), _transaction_manager.state);
		return 0;
	}

	return 1;
}

/**
 * Posle data na prvek site adresovany svym short id.
 * Jakmile funkce data prevezme, bude je odesilat a dokud to neposle cele/nebude fail, neprijme nic dalsiho.
 * Vstupni parametry mohou prestat platit po ukonceni funkce, funkce si data nakopiruje k sobe.
 *
 * @return Zaporne hodnoty, kdyz data byla odmitnuta. Kladne hodnoty vcetne nuly jsou v poradku (je to TID transakce).
 */
int16_t ProtocolBase::send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool need_ack, int16_t tid, uint32_t timeout){

	PROT_BASE_TRACE("[BASE][%s] send_data: begin\n", print_itf());

	/*
	 * LARGE DATA
	 */
	if(data_len > BASE_TRANSACTION_MAX_DATA_LEN){
		PROT_BASE_ERROR("[BASE][%s] send_data: max data length exceed (len=%d, max=%d)\n", print_itf(), data_len, BASE_TRANSACTION_MAX_DATA_LEN );
		return PROT_BASE_SEND_MAX_DATA_LEN;
	}

	/*
	 * BASE NOT READY
	 */
	if(_state != BASE_STATE_READY){
		PROT_BASE_TRACE("[BASE][%s] send_data: base not ready (state=%d)\n", print_itf(), _state);
		return PROT_BASE_SEND_NOT_READY;
	}

	// začne počítat čas, který mi zbývá na vyřízení transakce
	_transaction_tx.countdown_trans.countdown_ms(timeout);
	_transaction_tx.timeout = timeout;

	/*
	 * NĚJAK POŘEŠIT
	 */
	uint32_t tim;
	tim = 500;

	/*
	 * WRITEABLE CHECK
	 */
	if(_driver->writeable(tim)){
		PROT_BASE_TRACE("[BASE][%s] send_data: writeable\n", print_itf());	// poslat
	}else {
		PROT_BASE_ERROR("[BASE][%s] send_data: not writeable\n", print_itf());	// Neposlu nic.
		return PROT_BASE_SEND_FREE_TIME_SLOT_SECOND;
	}

	// Splneny podminky volnosti sbernici, udelam si kopii dat a zahaim vysilani.
	memcpy(_transaction_tx.data, data, data_len);
	_transaction_tx.len = data_len;
	_transaction_tx.dest_short_id = dest_short_id;
	_transaction_tx.need_ack = need_ack;

	// tady se dopočítá počet packetů, z kolika bude složena transakce
	_transaction_tx.pckt_cnt = get_pckt_cnt(data_len);

	_transaction_tx.pid_current = 0;
	_transaction_tx.pid_acked	= -1;

	//_transaction_tx.pckt_repeat_cntr = 0;					// Vynuluju citac opakovani pcktu pri chybe.
	_transaction_tx.tid = tid;							// Na ID transakce mam 12b.
	_transaction_tx.waiting_for_ack = false;			// Nez vyslu prvni pckt, necekam na ACK.

	_state = BASE_STATE_BUSY_TX;					// Jsem ve stavu vysilani - odstartuju vysilani.
	PROT_BASE_INFO("[BASE][%s] send_data: tran 0x%02X->%04d, NEW TX TRANSACTION created, timeout = %d\n", print_itf(), _transaction_tx.dest_short_id, _transaction_tx.tid, _transaction_tx.countdown_trans.left_ms());

	PROT_BASE_TRACE("[BASE][%s] send_data: function returns %d\n", print_itf(), tid);
	return tid;

}

int16_t receive_data(uint8_t *data, uint16_t data_len){

}

#if defined(TARGET_BYZANCE_YODAG2)
uint32_t ProtocolBase::get_monitor_radio_cntr(void){
	return _monitor_radio_cntr;
}

void ProtocolBase::set_monitor_radio_cntr(uint32_t cntr){
	_monitor_radio_cntr = cntr;
}
#endif

/*
 * Mrkne se, jestli nemá příchozí packety v bufferu
 * @param pckt - pokud vrátí normální typ, param se naplní přijatým packetem
 * @return -3 - nepatri do teto ani predchozi transakce
 * @return -2 - neni pro me
 * @return -1 - crc fail
 * @return 0 - nic nepřišlo v prubehu teto kontroly
 * @return 1 - je to typ ACK
 * @return 2 - jsou to data
 */
int ProtocolBase::analyze_packet(BasePcktUnionTypeDef *pckt){

	PROT_BASE_TRACE("[BASE][%s] analyze_packet: start\n", print_itf());

	// Zkontroluji platnost CRC
	// dokud nemam overeno CRC, vsechny dalsi operace jsou nevalidni, protoze data muzou byt rozbita
	if(is_crc_valid(pckt) == 0){
		PROT_BASE_WARNING("[BASE][%s] analyze_packet: incomming packet is corrupted\n", print_itf());
		return -1;
	} else {
		PROT_BASE_TRACE("[BASE][%s] analyze_packet: CRC check OK\n", print_itf());
	}

	// jsou data pro me, popr. je to broadcast?
	if((get_pckt_dest_id(pckt) != _my_id) && (get_pckt_dest_id(pckt) != SHORT_ID_BROADCAST)){
		PROT_BASE_DEBUG("[BASE][%s] analyze_packet: foreign packet, myID=0x%03X, DestID=0x%03X\n", print_itf(), _my_id, get_pckt_dest_id(pckt));
		return -2;
	} else {
		PROT_BASE_TRACE("[BASE][%s] analyze_packet: packet is for me\n", print_itf());
	}

	// je to ACK?
	if(is_pckt_ack(pckt)){
		PROT_BASE_DEBUG("[BASE][%s] analyze_packet: type::ACK\n", print_itf());

		// čekám vůbec ACK?! Pokud ne, zahazuju.
		if(!_transaction_tx.waiting_for_ack){

			PROT_BASE_INFO("[BASE][%s][RX] ACK jsem necekal, zahodim ho.\n", print_itf());
			return -7;

		// čekal jsem ACK, mrknu se na něj
		}else{

			// je to vůbec validní ACK?!
			if(is_ack_valid(pckt)){
				return 1;
			}

			return -8;

		}

	// Pokud to není ACK, musí to být data.
	} else {
		PROT_BASE_DEBUG("[BASE][%s] analyze_packet: type::DATA\n", print_itf());
		return 2;
	}

	PROT_BASE_TRACE("[BASE][%s] analyze_packet: end\n", print_itf());

	return -3;
}


/*
 * @param: zpracovany packet
 * @return: zaporne cislo - chyba
 * @return: 1 - bude se odesilat ACK
 */
int ProtocolBase::handle_rx_data(BasePcktUnionTypeDef *rx_pckt){

	PROT_BASE_TRACE("[BASE][%s] handle_rx_data: start\n", print_itf());

	// Vysílám něco? Nečekám žádné příchozí data.
	if(_state == BASE_STATE_BUSY_TX){
		PROT_BASE_DEBUG("[BASE][%s] rx: pckt 0x%02X<-%04d::%04d DISCARDED\n", print_itf(), rx_pckt->pckt.bSrcID, rx_pckt->pckt.tid, rx_pckt->pckt.pid);
		return -1;
	}

	// Nic zrovna nedělám a přišel nový datový packet?
	if(_state == BASE_STATE_READY){

		// Může to být začátek nové transakce.
		if((rx_pckt->pckt.pid == 0)){

			// transakce se musí dokončit do tohoto timeoutu, jinak se prohlásí za neplatnou
			_transaction_rx.countdown_trans.countdown_ms(TIMEOUT_TRANSACTION_RX);

			PROT_BASE_INFO("[BASE][%s] rx: tran 0x%02X<-%04d, NEW RX TRANSACTION created, timeout = %d\n", print_itf(), rx_pckt->pckt.bSrcID, rx_pckt->pckt.tid, _transaction_rx.countdown_trans.left_ms());

			_state = BASE_STATE_BUSY_RX;	// Nastavim si status.

			_transaction_rx.pid_expected = 0;

			// Novy stav prijimaciho bufferu - buffer jsem zacal pouzivat, nesahat na neho z vnejsku.
			_transaction_rx.picked_up = PICKED_UP_STATES_BUSY;

			// Ulozim si s kym jsem zacal komunikovat.
			_transaction_rx.src_short_id = get_pckt_src_id(rx_pckt);

			// Ulozim si i ID transakce (TID).
			_transaction_rx.tid = get_pckt_tid(rx_pckt);

			// z kolika packetů se transakce skládá
			_transaction_rx.pckt_cnt = get_pckt_cnt(rx_pckt);

			_transaction_rx.len = 0;

		// nic nepřijímám, ale to co přišlo není začátek nové transakce
		} else {
			PROT_BASE_DEBUG("[BASE][%s] rx: pckt 0x%02X<-%04d::%04d DISCARDED, expecting begin of transaction\n", print_itf(), rx_pckt->pckt.bSrcID, rx_pckt->pckt.tid, rx_pckt->pckt.pid);
			return -2;
		}
	}

	// jsem v procesu příjmu. Příchozí packety budu zpracovávat.
	if(_state == BASE_STATE_BUSY_RX){

		// Jsem uprostřed komunikace a odesilatel je stejný, jakého očekávám
		if((get_pckt_index(rx_pckt) != 0) && (_transaction_rx.src_short_id != get_pckt_src_id(rx_pckt))){
			PROT_BASE_DEBUG("[BASE][%s][RX] Neplatne SRC ID, got=0x%03X, expected=0x%03X.\n", print_itf(), get_pckt_src_id(rx_pckt), _transaction_rx.src_short_id);
			return -1;
		}

		// Muze to byt sice muj pckt, ale patri do teto transakce? Neni to neco zbloudileho?
		if(_transaction_rx.tid != get_pckt_tid(rx_pckt)){
			PROT_BASE_DEBUG("[BASE][%s][RX] Packet transaction ID nesedi, zahodim (expected=%d, got=%d)\n", print_itf(), _transaction_rx.tid, get_pckt_tid(rx_pckt));
			return -3;
		}

		// Overim, jestli prijmam ocekavany pckt (tzn. mam prijmuto 0 az 5 a ted cekam 6, nemuzu prijmout 7, 8, atp.)
		if(rx_pckt->pckt.pid != _transaction_rx.pid_expected){

			PROT_BASE_INFO("[BASE][%s] rx: data 0x%02X<-%04d::%04d is UNEXPECTED\n", print_itf(), rx_pckt->pckt.bSrcID, rx_pckt->pckt.tid, rx_pckt->pckt.pid);

			// Pckty s nizsim cislem (starsi) potvrdim, aby mi odesilatel poslal dalsi.
			if(_transaction_rx.pid_expected > rx_pckt->pckt.pid){

				PROT_BASE_DEBUG("[BASE][%s] rx: packet is too OLD (expected pid=%d, received pid=%d).\n", print_itf(), _transaction_rx.pid_expected, rx_pckt->pckt.pid);

				return 1;

			// U moc novych packetu drzim hubu a nepotvrzuju je, protoze potrebuju starsi
			} else {
				PROT_BASE_WARNING("[BASE][%s] rx: packet is too NEW (expected pid=%d, received pid=%d).\n", print_itf(), _transaction_rx.pid_expected, rx_pckt->pckt.pid);

				return -4;
			}
		}

		PROT_BASE_INFO("[BASE][%s] rx: data 0x%02X<-%04d::%04d/%04d ACCEPTED\n", print_itf(), rx_pckt->pckt.bSrcID, rx_pckt->pckt.tid, rx_pckt->pckt.pid, _transaction_rx.pckt_cnt -1);

		// Vsechno v pohode, ulozim si cislo prijateho a ocekavaneho pcktu.
		_transaction_rx.pid_current = rx_pckt->pckt.pid;

		// Je aktualne prijaty packet ten POSLEDNI z celych dat? Ano, je posledni.. (-1 ptz pckty cisluju od 0 a v pcktu je jejich pocet)
		bool last_pckt = _transaction_rx.pid_current == (get_pckt_cnt(rx_pckt) - 1);
		int16_t data_part_len;
		if(last_pckt){
			data_part_len = get_pckt_length(rx_pckt) - (get_pckt_cnt(rx_pckt) - 1)*PCKT_SIZE_DATA; // Spocitam si, kolik bytu v poslednim packetu je opravdu datovych.
		}else{
			data_part_len = PCKT_SIZE_DATA;	// Datovy packet je plne obsazeny.
		}

		// Vyzvednu si cista data z packetu a ulozim.
		PROT_BASE_DEBUG("[BASE][%s] rx: data picked up (%dBytes).\n", print_itf(), data_part_len);

		// TODO: vyndám payload přijatých dat
		//pick_up_pure_data(&rx_pckt, data_part_len);

		/*
		 * Vyndá payload z packetu a přidá k transakci
		 */
		memcpy((void *)&_transaction_rx.data[_transaction_rx.len], (const void*)rx_pckt->pckt.data, data_part_len); // Prekopiruju cista data.
		_transaction_rx.len += data_part_len;	// Inkrementuju si citac v Rx bufferu dat.

		// Pro posledni pckt ukoncim celou transakci.
		if(last_pckt){

			PROT_BASE_INFO("[BASE][%s] rx: trans 0x%02X<-%04d RX FINISHED in %d ms\n", print_itf(), _transaction_rx.src_short_id, _transaction_rx.tid, TIMEOUT_TRANSACTION_RX - _transaction_rx.countdown_trans.left_ms());

			// Doplnim o ukoncujici informace do bufferu cistych dat (je v nem jedna cela transakce).
			_transaction_rx.picked_up = PICKED_UP_STATES_DATA_PREPARED;	// Nova data pripravena k vyzvednuti.

			//_rx_pid_current	= -1;	// Reinit na vychozi hodnotu.
			_transaction_rx.pid_expected	= 0;	// Reinit na vychozi hodnotu.

			PROT_BASE_TRACE("[BASE][%s] rx: calling finished callback\n", print_itf());
			if(_base_callback_rx_finished){
				_base_callback_rx_finished.call(&_transaction_rx);
				//temp->picked_up = PICKED_UP_STATES_DATA_PICKED;
			}

			PROT_BASE_DEBUG("[BASE][%s] rx: switching to READY state\n", print_itf());
			_state = BASE_STATE_READY;

			return -5;

		} else {

			_transaction_rx.pid_expected = rx_pckt->pckt.pid + 1;
		}

		return 1;

	}

	return -6;

}


/**********************************************************
 *
 * ########    ##  ##
 *    ##        ####
 *    ##         ##
 *    ##        ####
 *    ##       ##  ##
 *
 * State machine - odesilani packetu z MCU
 **********************************************************/
void ProtocolBase::handle_tx_data(void){

	if(_transaction_tx.need_ack){

		// současný packet byl potvrzený -> můžu poslat nový
		if(_transaction_tx.pid_current==_transaction_tx.pid_acked){

				PROT_BASE_DEBUG("[BASE][%s] tx: last packet ACK was OK\n", print_itf());
				_transaction_tx.pid_current++;

		// budu posílat stejný packet
		} else {
			// tu bych se mohl zeptat, jestli je to první
			PROT_BASE_INFO("[BASE][%s] tx: last packet ack ERROR, curr=%d, acked=%d\n", print_itf(), _transaction_tx.pid_current, _transaction_tx.pid_acked);
		}

	// neočekávám ACK -> zrovna můžu poslat další packet
	} else {
		PROT_BASE_TRACE("[BASE][%s] tx: ack check skipped\n", print_itf());
	}

	PROT_BASE_DEBUG("[BASE][%s] tx: data 0x%02X->%04d::%04d/%04d SENDING, remaining timeout = %d\n", print_itf(), _transaction_tx.dest_short_id, _transaction_tx.tid, _transaction_tx.pid_current, _transaction_tx.pckt_cnt -1, _transaction_tx.countdown_trans.left_ms());

	BasePcktUnionTypeDef	tx_pckt;

	// Vytvorim dalsi pckt a poslu ho.
	create_data_pckt(&tx_pckt, _transaction_tx.dest_short_id, &_transaction_tx.data[(_transaction_tx.pid_current) * PCKT_SIZE_DATA], _transaction_tx.len, _transaction_tx.pid_current, false, _transaction_tx.need_ack, _transaction_tx.tid);
	int pom = _driver->send_pckt(tx_pckt.all, PCKT_SIZE_ALL, 100);
	if(pom < 0){
		PROT_BASE_WARNING("[BASE][%s] tx: sending failed (err=%d)\n", print_itf(), pom);
	}

	PROT_BASE_INFO("[BASE][%s] tx: data 0x%02X->%04d::%04d/%04d SENT\n", print_itf(), _transaction_tx.dest_short_id, _transaction_tx.tid, _transaction_tx.pid_current, _transaction_tx.pckt_cnt -1);

	// Budu, nebo nebudu cekat na ACK?
	if(_transaction_tx.need_ack){
		_transaction_tx.waiting_for_ack = true;
		_transaction_tx.countdown_ack.countdown_ms(TIMEOUT_ACK);
		PROT_BASE_DEBUG("[BASE][%s] tx: data 0x%02X->%04d::%04d waiting for ACK for %d ms\n", print_itf(), _transaction_tx.dest_short_id, _transaction_tx.tid, _transaction_tx.pid_current, _transaction_tx.countdown_ack.left_ms());
	} else {
		_transaction_tx.waiting_for_ack = false;
		PROT_BASE_DEBUG("[BASE][%s] tx: data 0x%02X->%04d::%04d waiting for ACK skipped\n", print_itf(), _transaction_tx.dest_short_id, _transaction_tx.tid, _transaction_tx.pid_current);
	}

	// Byl to posledni pckt?
	if(_transaction_tx.pid_current >= (get_pckt_cnt(_transaction_tx.len) - 1)){

		PROT_BASE_DEBUG("[BASE][%s] tx: calling tx finished callback\n", print_itf());

		_transaction_tx.tid_previous = _transaction_tx.tid;	// Poznamenam si TID posledni uspesne transakce

		if(_base_callback_tx_finished){
			_base_callback_tx_finished.call(&_transaction_tx);
		}

		PROT_BASE_INFO("[BASE][%s] tx: tran 0x%02X->%04d FINISHED in %d ms\n", print_itf(), _transaction_tx.dest_short_id, _transaction_tx.tid, _transaction_tx.timeout - _transaction_tx.countdown_trans.left_ms());

		// ukončení vysílacího stavu
		_state = BASE_STATE_READY;
		return;


	}

}

char * ProtocolBase::print_itf(void){
	static char itf_array[20];

	switch(_my_itf){
		case ITF_NRF:
			sprintf(itf_array, "NRF");
			break;
		case ITF_RS485:
			sprintf(itf_array, "485");
			break;
		case ITF_ERROR:
			sprintf(itf_array, "ITF_ERROR");
			break;
		case ITF_UNKNOWN:
			sprintf(itf_array, "ITF_UNKNOWN");
			break;
		default:
			sprintf(itf_array, "ITF - default ");
			PROT_BASE_WARNING("[BASE] unknown interface (%d)\n", (uint32_t) _my_itf);
	}
	return itf_array;
}


/**
 * Funkce vytvori jeden datovy packet s definovanou strukturou.
 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
 * @param uiID - Short ID prijemce dat
 * @param uiLenLength - celkova delka dat (napric vsemi packetu, kdyz jsou data rozdelena na vice packetu), v Bytech
 * @param uiLenCntr - pocitadlo packetu, tj. poradove cislo packetu. Zacina od nuly.
 * @param pucData - pointer na cista data k odeslani
 * @param uiDataLength - kolik z cistych dat se nakopiruje do packetu (pozor, ma vliv na delku packetu a nejde o celkovou delku dat)
 */
void ProtocolBase::create_data_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, const uint8_t* data, uint16_t data_len, uint16_t pckt_cntr, bool is_ack, bool need_ack, int16_t transaction_id){

	PROT_BASE_TRACE("[BASE][%s] create_pckt: start\n", print_itf());

	// Naplnim strukturu pcktu.
	pckt->pckt.bDestID = dest_id;
	pckt->pckt.bSrcID = _my_id;
	pckt->pckt.bIsAck = is_ack ? 1 : 0;
	pckt->pckt.bNeedAck = need_ack ? 1 : 0;

	pckt->pckt.bTransLen = data_len;
	pckt->pckt.pid = pckt_cntr;
	pckt->pckt.bHopsCntr = 0;
	pckt->pckt.tid = transaction_id;

	memcpy(pckt->pckt.data, data, PCKT_SIZE_DATA);	// Prekopiruju vlastni data.
	pckt->pckt.bCRC = calc_crc(pckt);				// Dopocitam CRC.

	show_packet(pckt);

	PROT_BASE_TRACE("[BASE][%s] create_pckt: end\n", print_itf());
}


/**
 * Funkce vygeneruje ACK packet dle zadanych parametru.
 * Struktura packetu je stejna jako u ostatnich packetu, jen datova cast je touto funkci definovana.
 * @param pucPckt - pointer na misto v pameti, kam bude vysledny packet ulozen
 * @param uiID - short ID odesilatele ACK
 * @param ack_pckt_num - cislo packetu, na ktery posilam ACK (tj. potvrzuju pckt c. 5, poslu zde 5)
 */
void ProtocolBase::create_ack_pckt(BasePcktUnionTypeDef * pckt, int16_t dest_id, int16_t ack_pckt_num, int16_t transaction_id){
	static uint8_t ack_data[PCKT_SIZE_DATA];
	char pole[24];

	// TODO: skutečně je to nutné??
	sprintf(pole, "%04dsrc%02X,dst%02X", transaction_id, _my_id, dest_id);

	ack_data[0] = '*';	// Cela ACK data maji delku PCKT_ACK_LENGTH
	ack_data[1] = 'A';
	ack_data[2] = 'C';
	ack_data[3] = 'K';
	ack_data[4] = '*';
	ack_data[5] = (uint8_t) ((ack_pckt_num >> 8) & 0xFF);   // MSB;
	ack_data[6] = (uint8_t) ((ack_pckt_num >> 0) & 0xFF);

	memcpy(&ack_data[7], pole, strlen(pole));	// fixme jen pro debug

	ack_data[7 + strlen(pole)] = 0;	// Dal uz muze byt cokoliv

	create_data_pckt(pckt, dest_id, ack_data, PCKT_ACK_LENGTH, ack_pckt_num, true, false, transaction_id);
}
