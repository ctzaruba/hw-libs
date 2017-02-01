/**
 ******************************************************************************
 * File Name			: nrf905_mbed.cpp
 * Author				: Ing. Martin Borýsek
 * Description			: This file handles nrf905 data flow
 * Version				: 0.1
 *
 * How to use this library?
 *
 ******************************************************************************/

/*
 TODO:
 */

// !!! neni definovano pro BUSKITG2
#if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_WRLSKITG2)

#include "nrf905_mbed.h"
#include "mbed.h"
#include "ByzanceLogger.h"
#include "Sender.h"


/**
 * NRF905 constructor
 *
 * @param 	byz_spi	pointer to instance of spi
 * @param 	csn		chip select
 * @param 	ce		ce pin
 * @param 	pwr		pwr pin
 * @param 	txe		txe pin
 * @param 	dr		dr pin
 * @param 	am		am pin
 * @param 	cd		cd pin
 * @return	Return code NRF905_status_t
 */
NRF905::NRF905(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr,
		PinName txe, PinName dr, PinName am, PinName cd) :
		nrf_csn(csn), nrf_ce(ce), nrf_pwr(pwr), nrf_txe(txe), nrf_dr(dr), nrf_am(
				am), nrf_cd(cd) {

	WIRELESS_TRACE("wireless: constructor: begin\n");

	uint8_t buff[32];
	uint32_t len = 0;

	// startovní konfigurace pinů
	nrf_csn = 1;
	nrf_pwr = 1; // nRF905 power on
	nrf_ce = 0; // Set nRF905 in standby mode
	nrf_txe = 0; // set radio in Rx mode

	nrf_spi = byz_spi;
	nrf_spi->format(8, 0);// todo: pohlídat si format, jestli je druhý parametr správně

#if defined(TARGET_BYZANCE_YODAG2)
	nrf_spi->frequency(5250000);
#endif

	wait_ms(3);
	// vždy po inicializaci se musí zapsat aspoň nějaká konfigurace,
	// protože po ztrátě napájení se konfigurace z čipu SMAŽE
	write_default_config();
	wait_ms(3);

	// zaregistruje interrupt na náběžnou hranu jako pointer na fukci dr_interrupt
	nrf_dr.rise(callback(this, &NRF905::dr_interrupt));
	//nrf_dr.fall(callback(this, &NRF905::dr_fall));

	// zaregistruje interrupt na náběžnou hranu jako pointer na fukci am_interrupt
	if (am != NC) {
		nrf_am.rise(callback(this, &NRF905::am_interrupt));
	}

	// zaregistruje interrupt na náběžnou hranu jako pointer na fukci cd_interrupt
	if (cd != NC) {
		nrf_cd.rise(callback(this, &NRF905::cd_interrupt));
	}

	// defaultně je čip v příjmu
	set_rx();

	// todo: tady byla ještě funkce rx_packet, aby procesor z čipu natvrdo vyčetl po startu data, pokud tam nějaké byly
	// todo: asi to tu není potřeba, ale kdo ví
	rx_packet(buff, &len);

	WIRELESS_TRACE("wireless: constructor: end\n");

}

/**
 * NRF905 constructor
 *
 * @param 	val
 * @param 	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::read_status(uint8_t *val, int ms){

	WIRELESS_TRACE("wireless: read_status: begin\n");

	osStatus status;
	status = nrf_spi->_mutex.lock(ms);
	if(status!=osOK){
		WIRELESS_ERROR("wireless: read_status: lock unsucessfull\n");
		return NRF905_STATUS_BUSY;
	}

	nrf_csn = 0;

	*val = nrf_spi->write(0xFF);

	nrf_csn = 1;

	status = nrf_spi->_mutex.unlock();
	if(status!=osOK){
		WIRELESS_ERROR("wireless: read_status: unlock unsucessfull\n");
		return NRF905_STATUS_GENERAL_ERROR;
	}

	WIRELESS_TRACE("wireless: read_status: end\n");

	return NRF905_STATUS_OK;
}

/**
 * Read configuration
 *
 * @param 	conf
 * @param 	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::read_config(uint8_t *conf, int ms) {

	WIRELESS_TRACE("wireless: read_config: zacatek\n");

	osStatus status;
	status = nrf_spi->_mutex.lock(ms);
	if(status!=osOK){
		WIRELESS_ERROR("wireless: read_config: lock unsucessfull\n");
		return NRF905_STATUS_BUSY;
	}

	NRF905_Cmd_TypeDef cmd = NRF905_RC;

	nrf_csn = 0;
	nrf_spi->write(cmd);

	for (int i = 0; i < 10; i++) {
		conf[i] =nrf_spi->write(0x00);
	}

	nrf_csn = 1;

	status = nrf_spi->_mutex.unlock();
	if(status!=osOK){
		WIRELESS_ERROR("wireless: read_config: unlock unsucessfull\n");
		return NRF905_STATUS_GENERAL_ERROR;
	}

	WIRELESS_TRACE("wireless: read_config: konec\n");

	return NRF905_STATUS_OK;
}

/**
 * Write configuration
 *
 * @param	conf
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::write_config(uint8_t *conf, int ms) {

	WIRELESS_TRACE("wireless: write_config: zacatek\n");

	osStatus status;
	status = nrf_spi->_mutex.lock(ms);
	if(status!=osOK){
		WIRELESS_ERROR("wireless: write_config: lock unsucessfull\n");
		return NRF905_STATUS_BUSY;
	}

	NRF905_Cmd_TypeDef cmd = NRF905_WC;

	nrf_csn = 0;
	nrf_spi->write(cmd);

	for (int i = 0; i < 10; i++) {
		nrf_spi->write(conf[i]);
	}

	nrf_csn = 1;

	status = nrf_spi->_mutex.unlock();
	if(status!=osOK){
		WIRELESS_ERROR("wireless: write_config: unlock unsucessfull\n");
		return NRF905_STATUS_GENERAL_ERROR;
	}

	WIRELESS_TRACE("wireless: write_config: konec\n");

	return NRF905_STATUS_OK;
}

/**
 * Write default configuration
 *
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::write_default_config(int ms) {

	WIRELESS_TRACE("wireless: write_default_config: zacatek\n");

	osStatus status;
	status = nrf_spi->_mutex.lock(ms);
	if(status!=osOK){
		WIRELESS_ERROR("wireless: write_default_config: lock unsucessfull\n");
		return NRF905_STATUS_BUSY;
	}

#if defined(TARGET_BYZANCE_YODAG2)
	const uint8_t default_config[10] = {
		0x6C,					// channel
		0x0C,					// paPwr +10 dBm
		0x44,					// TxAfw+RxAfw = 4
		0x20, 0x20,				// TxPw + RxPw = 32
		0xE7, 0xE7, 0xE7, 0xE7, 	// address
		0x58// 8bit CRC, CRC EN, 16MHz XTAL, no external signal, output freq 500 kHz
	};
#endif

#if defined(TARGET_BYZANCE_WRLSKITG2)
	const uint8_t default_config[10] = {
		0x6C,					// channel
		0x0C,// paPwr +10 dBm
		0x44,// TxAfw+RxAfw = 4
		0x20, 0x20,// TxPw + RxPw = 32
		0xE7, 0xE7, 0xE7, 0xE7, // address
		0x40// 8bit CRC, CRC EN, 4MHz XTAL, no external signal, output freq 500 kHz
	};
#endif

	NRF905_Cmd_TypeDef cmd = NRF905_WC;

	nrf_csn = 0;
	nrf_spi->write(cmd);

	for (int i = 0; i < 10; i++) {
		nrf_spi->write(default_config[i]);
	}

	nrf_csn = 1;

	status = nrf_spi->_mutex.unlock();
	if(status!=osOK){
		WIRELESS_ERROR("wireless: write_config: unlock unsucessfull\n");
		return NRF905_STATUS_GENERAL_ERROR;
	}

	WIRELESS_TRACE("wireless: write_default_config: konec\n");

	return NRF905_STATUS_OK;
}

/**
 * Switch to TX mode
 *
 * @param	none
 * @return	none
 */
void NRF905::set_tx(void) {

	WIRELESS_TRACE("set_tx begin; am=%d, dr=%d, ce=%d, txe=%d\n", (nrf_am==1)?1:0, (nrf_dr==1)?1:0, (nrf_ce==1)?1:0, (nrf_txe==1)?1:0);

	if (NRF905_status != NRF905_TX) {
		WIRELESS_TRACE(" set_tx: prepinam do TX\n");

		nrf_txe = 1;
		nrf_ce = 1;

		NRF905_status = NRF905_TX;
		// delay for mode change(>=650us)
		wait_us(650);
	} else {
		WIRELESS_TRACE(" set_tx: uz jsem v TX, nedelam nic\n");
	}

	WIRELESS_TRACE("set_tx end; am=%d, dr=%d, ce=%d, txe=%d\n", (nrf_am==1)?1:0, (nrf_dr==1)?1:0, (nrf_ce==1)?1:0, (nrf_txe==1)?1:0);

}

/**
 * Switch to RX mode
 *
 * @param	none
 * @return	none
 */
void NRF905::set_rx(void) {

	WIRELESS_TRACE("wireless: set_rx begin; am=%d, dr=%d, ce=%d, txe=%d\n", (nrf_am==1)?1:0, (nrf_dr==1)?1:0, (nrf_ce==1)?1:0, (nrf_txe==1)?1:0);

	if (NRF905_status != NRF905_RX) {
		WIRELESS_TRACE(" wireless: set_rx: prepinam do RX\n");

		nrf_txe = 0;
		nrf_ce = 1;

		NRF905_status = NRF905_RX;

		// delay for mode change(>=650us)
		wait_us(650);
	} else {
		WIRELESS_TRACE(" wireless: set_tx: uz jsem v RX, nedelam nic\n");
	}

	WIRELESS_TRACE("wireless: set_rx end; am=%d, dr=%d, ce=%d, txe=%d\n", (nrf_am==1)?1:0, (nrf_dr==1)?1:0, (nrf_ce==1)?1:0, (nrf_txe==1)?1:0);
}

/**
 * Transfer packet
 *
 * @param	buff
 * @param	len
 * @param	addr
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::tx_packet(uint8_t *buff, uint32_t len, uint32_t addr, int ms) {

	WIRELESS_TRACE("wireless: tx_packet: begin, len = %d, addr=0x%08X\n", len, addr);

	// wait for mutex lock
	osStatus status;
	status = nrf_spi->_mutex.lock(ms);
	if(status!=osOK){
		WIRELESS_ERROR("wireless: tx_packet: lock unsucessfull\n");
		return NRF905_STATUS_BUSY;
	}

	NRF905_Cmd_TypeDef cmd;
	uint8_t i;

	/*
	 * WRITE TX ADDRESS
	 */

	nrf_csn = 0;

	cmd = NRF905_WTA; // write tx address
	nrf_spi->write(cmd);

	uint8_t pole_adresy[4];
	pole_adresy[3] = ((uint8_t) (addr >> 24)) & 0xFF;
	pole_adresy[2] = ((uint8_t) (addr >> 16)) & 0xFF;
	pole_adresy[1] = ((uint8_t) (addr >>  8)) & 0xFF;
	pole_adresy[0] = ((uint8_t) (addr >>  0)) & 0xFF;

	for (int k = 0; k < 4; k++) {
		nrf_spi->write(pole_adresy[k]);
	}

	nrf_csn = 1;

	/*
	 * END OF WRITE TX ADDRESS
	 */

	/*
	 * SS PULSE
	 */
	wait_us(10);
	//wait_ms(1);

	/*
	 * WRITE TX PACKET
	 */

	nrf_csn = 0;

	cmd = NRF905_WTP; // write tx packet
	nrf_spi->write(cmd);

	// čip žere 32B platných dat, takže pokud jich posílám míň, je třeba je doplnit nulama
	for (i = 0; i < 32; i++) {
		if (i < len) {
			nrf_spi->write(buff[i]);
		} else {
			nrf_spi->write(0);
		}
	}

	nrf_csn = 1;

	/*
	 * END OF WRITE TX PACKET
	 */

	// přepne do režimu TX
	// funkce už má v sobě ochranu, že čip nepřepíná, pokud už v tomto režimu je
	// přepnutí trvá 650 mikrosekund
	set_tx();

	// Set TRX_CE high, start Tx data transmission, CE pulse
	//nrf_txe = 1;
	//nrf_ce = 1;
	//wait_us(10);
	//wait_ms(10);
	// při posílání se čeká, dokud jsou data kompletně odeslána
	//nrf_txe = 1;

	// az se data odeslou, DR skoci do 1, cimz se nastavi NRF905_sent na true

	wait_us(10);

	bool tx_timeout = 0;

	Timer t;
	t.start();

	// Bud budu cekat primo pres ISR na flag, nebo pouziju isgnal (zakomentovano)
	while (NRF905_sent != 1){
		if(t.read_ms()>200){
			tx_timeout = 1;
			break;
		}
	}

	// data byla odeslana (nebo timeout), ukoncim vysilaci rezim
	set_rx();

	NRF905_sent = 0;

	WIRELESS_ERROR("wireless: tx_packet: timer = %d ms\n", t.read_ms());

	status = nrf_spi->_mutex.unlock();
	if(status!=osOK){
		WIRELESS_ERROR("wireless: tx_packet: unlock unsucessfull\n");
		return NRF905_STATUS_GENERAL_ERROR;
	}

	if(tx_timeout){
		WIRELESS_TRACE("wireless: tx_packet: timeout; end\n");
		return NRF905_STATUS_TIMEOUT;
	}

	WIRELESS_TRACE("wireless: tx_packet: ok; end\n");
	return NRF905_STATUS_OK;

}

/**
 * Receive packet
 *
 * @param	buff
 * @param	len
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::rx_packet(uint8_t *buff, uint32_t *len, int ms) {

	WIRELESS_TRACE("wireless: rx_packet: zacatek\n");

	osStatus status;
	status = nrf_spi->_mutex.lock(ms);
	if(status!=osOK){
		WIRELESS_ERROR("wireless: rx_packet: lock unsucessfull\n");
		return NRF905_STATUS_BUSY;
	}

	NRF905_Cmd_TypeDef cmd;
	uint8_t i = 0;
	uint32_t msglen = 0;

	nrf_ce = 0;
	nrf_csn = 0;

	//wait_ms(1);

	// zapíše do čipu příkaz, že se bude vyčítat packet
	cmd = NRF905_RRP;
	nrf_spi->write(cmd);

	WIRELESS_TRACE("wireless: rx_packet: zacinam cist data\n");
	// vyclockava data ven, dokud pin DataReady nespadne do nuly, maximalne vsak 32 znaku
	for (i = 0; i < 32; i++) {
		buff[i] = nrf_spi->write(0x00);
		msglen++;
		if (nrf_dr == 0) {
			break;
		}
	}
	WIRELESS_TRACE("wireless: rx_packet: precetl jsem data\n");

	*len = msglen;

	nrf_csn = 1;
	//wait_ms(1);
	nrf_ce = 1;
	//wait_ms(1);

	status = nrf_spi->_mutex.unlock();
	if(status!=osOK){
		WIRELESS_ERROR("wireless: rx_packet: unlock unsucessfull\n");
		return NRF905_STATUS_GENERAL_ERROR;
	}

	WIRELESS_TRACE("wireless: rx_packet: konec\n");

	return NRF905_STATUS_OK;

}

/**
 * Get channel number
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetChNo(uint16_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint8_t tmp = 0;

	// precte celou konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetChNo: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp |= tmpconf[0] + ((tmpconf[1] & 0x01) << 8);	// 8b + 1b z chan num

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 * Set channel number
 *
 * @param val	hodnota 9b dlouha, zadny offset (cislo napr 0b10001100)
 * @param ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetChNo(uint16_t val, int ms) {

	// TODO: channel number by se měl zapisovat asi specialnim prikazem CC
	// odstavec SPI Instruction Set v datasheetu
	// https://www.sparkfun.com/datasheets/IC/nRF905_rev1_1.pdf

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetChNo: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmpconf[0] = val & 0xFF;		// Pouze spodnich 8b
	tmpconf[1] &= 0xFE;			// 9. bit vynuluju
	tmpconf[1] |= (val >> 8) & 0x01; // 9. bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetChNo: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 * Get auto retransmittion
 *
 * @param	val
 * @param 	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetAutoRetran(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetAutoRetran: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[1] & 0x20;
	tmp >>= 5;
	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 * Set auto retransmittion
 *
 * @param	val	number 0 or 1
 * @param 	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetAutoRetran(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetAutoRetran: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x20 >> 5);					// Vezmu jen informaci 0/1
	tmpconf[1] &= (~0x20);			// b5 v registru vynuluju
	tmpconf[1] |= (val << 5); 	// b5 bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetAutoRetran: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 * Get Reduce current in RX mode
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetRxRedPwr(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetRxRedPwr: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[1] & 0x10;
	tmp >>= 4;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 0b1/0b0
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetRxRedPwr(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxRedPwr: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x10 >> 4);				// Vezmu jen informaci 0/1
	tmpconf[1] &= (~0x10);		// b5 v registru vynuluju
	tmpconf[1] |= (val << 4);		// b5 bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxRedPwr: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetPaPwr(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetPaPwr: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[1] & 0x0C;
	tmp >>= 2;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 2b dlouha, tj. od 0b00 do 0b11
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetPaPwr(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetPaPwr: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x0C >> 2);					// Vezmu jen informaci 0/1
	tmpconf[1] &= (~0x0C);		// b2 a b3 v registru vynuluju
	tmpconf[1] |= (val << 2); 	// b2 a b3 nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetPaPwr: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetHfreqPll(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetHfreqPll: write unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	// vytahne prislusny bit a zarovna ho vpravo
	tmp = tmpconf[1] & 0x02;
	tmp >>= 1;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 1b dlouha, tj. 0b1 nebo 0b1
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetHfreqPll(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetHfreqPll: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x02 >> 1);					// Vezmu jen informaci 0/1
	tmpconf[1] &= (~0x02);			// b1 v registru vynuluju
	tmpconf[1] |= (val << 1); 	// b1 bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetHfreqPll: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetTxAfw(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetTxAfw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	// vytahne prislusne bity a zarovna je vpravo
	tmp = (tmpconf[2] & 0x70);
	tmp >>= 4;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 3b dlouha, tj. od 0b000 do 0b111
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetTxAfw(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetTxAfw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x70 >> 4);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[2] &= (~0x70);		// b6:b4 v registru vynuluju
	tmpconf[2] |= (val << 4); 	// b6:b4  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetTxAfw: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetRxAfw(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetRxAfw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = (tmpconf[2] & 0x07);

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 3b dlouha, tj. od 0b000 do 0b111
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetRxAfw(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxAfw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x07 >> 0);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[2] &= (~0x07);		// b2:b0 v registru vynuluju
	tmpconf[2] |= (val << 0); 	// b2:b0  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxAfw: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetRxPw(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetRxPw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = (tmpconf[3] & 0x3F);

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 6b dlouha, tj. od 0b00000 do 0b111111
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetRxPw(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxPw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x3F >> 0);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[3] &= (~0x3F);		// b5:b0 v registru vynuluju
	tmpconf[3] |= (val << 0); 	// b5:b0  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxPw: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetTxPw(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetTxPw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = (tmpconf[4] & 0x3F);

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param 	val = hodnota 6b dlouha, tj. od 0b00000 do 0b111111
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetTxPw(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetTxPw: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x3F >> 0);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[4] &= (~0x3F);		// b5:b0 v registru vynuluju
	tmpconf[4] |= (val << 0); 	// b5:b0  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetTxPw: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetRxAddress(uint32_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetRxAddress: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[8];
	tmp <<= 8;
	tmp |= tmpconf[7];
	tmp <<= 8;
	tmp |= tmpconf[6];
	tmp <<= 8;
	tmp |= tmpconf[5];

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetRxAddress(uint32_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[32];
	uint32_t len;

	// uloží si do pomocné proměnné adresu pro příjem, aby se s ní dalo pracovat jinde
	_address = val;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxAddress: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmpconf[8] = ((uint8_t) (val >> 24)) & 0xFF;
	tmpconf[7] = ((uint8_t) (val >> 16)) & 0xFF;
	tmpconf[6] = ((uint8_t) (val >>  8)) & 0xFF;
	tmpconf[5] = ((uint8_t) (val >>  0)) & 0xFF;

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetRxAddress: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	// todo: tohle možná zahodit
	// Bez vycteni paylodu - bez ohledu na to, ze tam nic neni - to kasle na zmenu adresu a neprijme to nic.
	rx_packet(tmpconf, &len);

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetCrcMode(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetCrcMode: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[9] & 0x80;
	tmp >>= 7;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param 	val = hodnota 1b dlouha, tj. 0b0 nebo 0b1
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetCrcMode(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetCrcMode: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x80 >> 7);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[9] &= (~0x80);		// b7 v registru vynuluju
	tmpconf[9] |= (val << 7); // b7  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetCrcMode: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param 	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetCrcEn(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetCrcEn: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[9] & 0x40;
	tmp >>= 6;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 1b dlouha, tj. 0b0 nebo 0b1
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetCrcEn(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetCrcEn: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x40 >> 6);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[9] &= (~0x40);		// b6 v registru vynuluju
	tmpconf[9] |= (val << 6); 	// b6  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetCrcEn: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetXof(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetXof: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[9] & 0x38;
	tmp >>= 3;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 3b dlouha, tj. od 0b000 do 0b111
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetXof(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetXof: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x38 >> 3);			// Vezmu jen informaci na spodnich trech bitech
	tmpconf[9] &= (~0x38);		// b5:b3 v registru vynuluju
	tmpconf[9] |= (val << 3); 	// b5:b3  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetXof: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetUpClkEn(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetUpClkEn: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[9] & 0x04;
	tmp >>= 2;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 1b dlouha, tj. 0b0 nebo 0b1
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetUpClkEn(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetUpClkEn: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x4 >> 2);		// Vezmu jen informaci na spodnich trech bitech
	tmpconf[9] &= (~0x04);		// b2 registru vynuluju
	tmpconf[9] |= (val << 2); // b2 bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetUpClkEn: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_GetUpClkFreq(uint8_t *val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];
	uint32_t tmp = 0;

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_GetUpClkFreq: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	tmp = tmpconf[9] & 0x03;

	*val = tmp;

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param	val = hodnota 2b dlouha, tj. od 0b00 do 0b11
 * @param	ms
 * @return	Return code NRF905_status_t
 */
NRF905_status_t NRF905::config_SetUpClkFreq(uint8_t val, int ms) {

	NRF905_status_t rc;
	uint8_t tmpconf[10];

	// precte konfiguraci fyzicky z chipu
	rc = read_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetUpClkFreq: read unsuccessful\n")
		return NRF905_STATUS_READ_ERROR;
	}

	val &= (0x3 >> 0);	// Vezmu jen informaci na spodnich trech bitech
	tmpconf[9] &= (~0x03);			// b1:b0 v registru vynuluju
	tmpconf[9] |= (val << 0); 	// b1:b0  bit nastavim podle parametru

	// zapise konfiguraci fyzicky do chipu
	rc = write_config(tmpconf, ms);
	if(rc!=NRF905_STATUS_OK){
		WIRELESS_ERROR("wireless: config_SetUpClkFreq: write unsuccessful\n")
		return NRF905_STATUS_WRITE_ERROR;
	}

	return NRF905_STATUS_OK;
}

/**
 *
 *
 * @param
 * @retval None
 */
void NRF905::attach_CD_callback(void (*function)(void)) {
	WIRELESS_TRACE("wireless: attaching CD interrupt\n");
	_cd_callback.attach(function);
}

/**
 *
 *
 * @param
 * @retval None
 */
void NRF905::attach_AM_callback(void (*function)(void)) {
	WIRELESS_TRACE("wireless: attaching AM interrupt\n");
	_am_callback.attach(function);
}

/**
 *
 *
 * @param	None
 * @retval	None
 */
void NRF905::attach_DR_callback(void (*function)(void)) {
	WIRELESS_TRACE("wireless: attaching DR interrupt\n");
	_dr_callback.attach(function);
}

/**
 *
 *
 * @param	None
 * @retval	None
 */
void NRF905::cd_interrupt(void) {
	WIRELESS_TRACE("wireless: cd_interrupt\n");
	if(_cd_callback){
		_cd_callback.call();
	}
}

/**
 *
 *
 * @param	None
 * @retval	None
 */
void NRF905::am_interrupt(void) {

	if(NRF905_status == NRF905_RX){
		WIRELESS_TRACE("wireless: am_interrupt: mode RX\n");
	} else if (NRF905_status == NRF905_TX){
		WIRELESS_TRACE("wireless: am_interrupt: mode TX\n");
	}

	if (_am_callback) {
		_am_callback.call();
	}
}

/*
 * Zpracuje interrupt
 *
 * @param	None
 * @retval	None
 */
void NRF905::dr_interrupt(void) {

	 // pokud je čip v režimu příjmu, zavolá se při Data Ready interruptu připojený callback
	if (NRF905_status == NRF905_RX) {
		WIRELESS_TRACE("wireless: dr_interrupt: mode RX\n");
		if(_dr_callback){
			_dr_callback.call();
		}
	}

	// pokud je čip v režimu vysílání, čeká se na Data Ready interrupt - terpve potom jsou data odeslána
	else if (NRF905_status == NRF905_TX) {
		WIRELESS_TRACE("wireless: dr_interrupt: mode TX\n");
		NRF905_sent = 1;
	} else {
		WIRELESS_ERROR("wireless: dr_interrupt: error\n");
	}
}

#endif
