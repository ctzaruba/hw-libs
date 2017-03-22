/*
 * WirelessPckt.cpp
 *
 *  Created on: 16. 11. 2016
 *      Author: Viktor
 */

#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)
#include "WirelessPckt.h"
#include "ByzanceCore.h"


class Sender;

/**
 * Konstruktor tridy.
 *
 * @param mosi
 * @param miso
 * @param sck
 * @param ce
 * @param pwr
 * @param txe
 * @param dr
 * @param am
 * @param cd
 */
WirelessPckt::WirelessPckt(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd) {
	_nrf905 = new NRF905(byz_spi, csn, ce, pwr, txe, dr, am, cd);

	_nrf905->attach_CD_callback(this, &WirelessPckt::cd_callback);
	_nrf905->attach_AM_callback(this, &WirelessPckt::am_callback);
	_nrf905->attach_DR_callback(this, &WirelessPckt::dr_callback);

	/*
	 * Poznámka: pokud to má být úplně korektní,
	 * v destruktoru musíš dealokovat všechno,
	 * co tady alokuješ přes new
	 */
	_timeout 		= 	new ProtocolTimeout;				// Struktura pro timeouty
    _pckt_working	= 	new ProtocolBasePckt;				// Struktura pro WORKING pckt.
    _pckt_buffer 	= 	NULL;								// Pointer na buffer pro ukladani CELYCH PRIJATACH pcktu.

    _writeable_timer = new Timer();
    _writeable_timer->start();

    _timeout->start();										// Pustim timeout timer
}


void WirelessPckt::attach_working_pckt_buff(ProtocolBasePcktBuff * pckt_buffer_loc){
	if(pckt_buffer_loc == NULL){
		WRLS_PCKT_ERROR("[WirelessPckt] ERROR: pckt_buffer was NULL\n\n");
	}
	_pckt_buffer = pckt_buffer_loc;
}


/**
 * Funkce pro odesilani dat (packetu) pres dane rozhrani.
 *
 * @param pcData	Pointer na data (Byty), ktera maji byt odeslana.
 * @param uiLength	Delka odesilanych dat (v Bytech)
 * @return - positive number: number of successfully written bytes
 *         - negative number: error code
 */
int WirelessPckt::send_pckt(uint8_t * pcData, uint16_t uiLength,  WritableTypeEnumTypeDef check_writeable){

	if(check_writeable){
		// interface is not writeable
		if(!writeable(check_writeable)){
			return -1;
		}
	}

	WRLS_PCKT_INFO("[WrlsTx] 0x%08X\n", _nrf_tx_address);
	uint8_t temp = (uint8_t) _nrf905->tx_packet(pcData, (uint32_t)uiLength, _nrf_tx_address);

	if(temp != NRF905_STATUS_OK){
		WRLS_PCKT_WARNING("[WirelessPckt][ERR] send_pckt: %d\n", temp);
		return -temp;
	} else {
		return uiLength;
	}
}

/**
 * Vymaze ROZPRACOVANY pckt (dalsi prijaty bytu bude zacatek noveho pcktu).
 */
void WirelessPckt::clear_working_pckt(void){
	_pckt_working->clear();
}



ProtocolTimeout * WirelessPckt::get_timeout(void){
	return _timeout;
}



bool WirelessPckt::is_ready(void){
	WRLS_PCKT_ERROR("[WirelessPckt][ERR] is_ready - implementovat\n\n\n");
	// todo [WirelessPckt][ERR] is_ready - implementova

	return true;
}





/**
 * Vyzvednu si data z bezdratu, vytvorim z nich pckt a ten predam dale.
 *
 * @param p		Struktura s prijatym pcketem.
 */
uint8_t WirelessPckt::data_ready(void) {
	NRF905_packet p;

	// Vyzvednu data fyzicky z NRF cipu.
	uint8_t temp = (uint8_t) _nrf905->rx_packet(p.data, &p.len);

	if(temp != NRF905_STATUS_OK){
		WRLS_PCKT_ERROR("[WirelessPckt][ERR] data_ready: %d\n", temp);
		return 1;
	}

  
	// Prichozi data si preulozim do pracovniho pcktu.
	memcpy((uint8_t *) _pckt_working->get_pckt()->all, (const uint8_t *) p.data, PCKT_SIZE_ALL);

	// Packet si ulozim.
	_pckt_buffer->add(_pckt_working->get_pckt());

	// Poznamenam si cas posledniho prijmu PCKTU.
	_timeout->save_last_received_time();
	_timeout->save_last_clean_time(_timeout->get_last_received_time());	// Kopii sem pres parametr (volani read_ms primo trva).
	return 0;
}

void WirelessPckt::cd_callback(void){
	WRLS_PCKT_DEBUG("CD ISR\n");
	_writeable_timer->reset();
}

void WirelessPckt::am_callback(void){
	WRLS_PCKT_DEBUG("AM ISR\n");
	_writeable_timer->reset();
}

void WirelessPckt::dr_callback(void){
	WRLS_PCKT_DEBUG("DR ISR\n");
	if(_dr_callback){
		_dr_callback.call();
	}
}

/**
 * callback nahoru do senderu pro nastaveni flagu rtos
 */
void WirelessPckt::attach_dr_callback(void (*function)(void)) {
	_dr_callback.attach(function);
}

/**
 */
void WirelessPckt::set_nrf_tx_address(uint32_t addr){
	WRLS_PCKT_DEBUG("[WirelessPckt][TX] set_nrf_tx_address=0x%08X\n", addr);
	_nrf_tx_address = addr;
}

/**
 */
uint8_t WirelessPckt::set_nrf_rx_address(uint32_t addr){
	WRLS_PCKT_DEBUG("[WirelessPckt][RX] set_nrf_Rx_address=0x%08X\n", addr);
	_nrf_rx_address = addr;

	uint8_t temp = (uint8_t) _nrf905->config_SetRxAddress(addr);

	if(temp != NRF905_STATUS_OK){
		WRLS_PCKT_ERROR("[WirelessPckt][ERR] data_ready: %d\n", temp);
		return 1;
	}

	return 0;
}


uint32_t WirelessPckt::get_nrf_tx_address(void){
	return _nrf_tx_address;
}

/**
 */
uint32_t WirelessPckt::get_nrf_rx_address(void){
	return _nrf_rx_address;
}

/**
 * Is interface writable?
 *
 * @param none
 * @return	- true==writable
 * 			- false=busy
 *
 */
bool WirelessPckt::writeable(WritableTypeEnumTypeDef type){

	if(_writeable_timer->read_ms()>=WRITEABLE_TIMEOUT_WIRELESS){
		return 1;
	}

	return 0;
}

#endif







