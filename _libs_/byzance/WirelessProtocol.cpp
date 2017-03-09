#include "WirelessProtocol.h"
#include "ByzanceSpi.h"

#ifdef NEKOMPILUJ_WIRELESS_PROTOCOL
#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_YODAG2)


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
	WirelessProtocol::WirelessProtocol(ByzanceSpi * byz_spi, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, DeviceStateStructTypeDef * my_id){
		WRLS_PROT_TRACE("[WirelessProtocol] Constructor.\n");

		_protocol 	= new ProtocolBase<WirelessPckt>(ITF_NRF);							// Instance obecne vrstvy protokolu.
    	_spckt		= new WirelessPckt(byz_spi, csn, ce, pwr, txe, dr, am, cd);			// Vytvoreni HW instance s odesli/prijmi pckt.
    	_protocol->attach_bus(_spckt);													// Do obecneho protokolu pridam HW rozhrani.
    	_protocol->attach_my_short_id(my_id);											// Prihodim odkaz na Short ID.
    	_spckt->attach_working_pckt_buff(_protocol->get_working_buff());				// DO HW casti dam odkaz na buffer pro ukladani pcktu.
    	_spckt->attach_dr_callback(this, &WirelessProtocol::dr_callback);				// Callback nahoru, thread safe obluha ISR prijmu z NRF pres SPI
	}



    /**
     * Uzivatelska funkce pro odesilani dat
     *
   	 * @param data 				Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param data_len 			Delka odesilanych dat.
	 * @param dest_short_id 	Adresa, kam maji byt data dorucena.
	 * @param dest_short_id		Data jsou csoucasti multitransakcniho prenosu.
	 * @param need_ack			Je vyzadaovana potvrzeni pres ACK.
     */
	int16_t WirelessProtocol::send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack, int16_t tx_id){
    	return _protocol->send_data(data, data_len, dest_short_id, multiple, need_ack, tx_id);

    }

    ProtocolBas * WirelessProtocol::get_base(void){
    	return _protocol;
    }

    /*
     * Pouziva se pro nastaveni/cteni Rx/Tx HW adresy NRF cipu.
     */
    WirelessPckt * WirelessProtocol::get_pckt(void){
    	return _spckt;
    }


    void WirelessProtocol::dr_callback(void){
    	if(_dr_callback){
    		_dr_callback.call();
    	}
    }
#endif

#endif


