#include "WirelessProtocol.h"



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
	WirelessProtocol::WirelessProtocol(PinName mosi, PinName miso, PinName sck, PinName csn, PinName ce, PinName pwr, PinName txe, PinName dr, PinName am, PinName cd, int16_t * psMyShortID){
		_tout = new ProtocolTimeout();														// Nova instance pro timeout.
		_tout->start();																		// Pustim timer
		_wpckt = new WirelessPckt(mosi, miso, sck, csn, ce, pwr, txe, dr, am, cd, _tout);	// Vytvoreni instance seriove linky se sluzbou pckt.
		_protocol = new ProtocolBase<WirelessPckt>(_wpckt, _tout, psMyShortID);				// Instance protokolu nad wireless pro YODU.
	}



	/**
	 * Uzivatelska funkce pro odesilani dat
	 *
	 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param ulLength 		Delka odesilanych dat.
	 * @param usShortID 	Adresa, kam maji byt data dorucena.
	 */
	uint8_t WirelessProtocol::send_data(uint8_t * data, uint32_t data_len, int16_t dest_short_id, DataTypes data_type){
		return _protocol->send_data(data, data_len, dest_short_id, data_type);
	}


	/**
		 * Zajisti odeslani binarky ulozene v externi FLASH pameti Yody do device.
		 * Staci zavolat a fce se o cele postara.
		 *
		 * @param uiLength		Delka binarky v Bytech.
		 * @param usShortID		Short ID device kam ma byt binarka dorucena.
		 */
	#if defined(TARGET_BYZANCE_YODAG2)
		uint8_t WirelessProtocol::send_bin(uint32_t bin_len, int16_t dest_short_id, DataTypes binary_type){
	    	return _protocol->send_bin(bin_len, dest_short_id, binary_type);
	    }

		void WirelessProtocol::attach_ext_mem(ExtMem * extmem){
			_protocol->attach_ext_mem(extmem);
		}
	#endif

	/**
	 * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
	 */
	void WirelessProtocol::state_machine(void){
		_protocol->state_machine();	// Nizsi vrstvy protokolu.
	}

	/**
	 * Je protokol pripraven k odesilani dat?
	 */
	bool WirelessProtocol::is_ready(void){
		return _protocol->is_ready();
	}

	ProtocolBase<WirelessPckt> * WirelessProtocol::get_base(void){
		return _protocol;
	}

    /**
     * Pristup k low level odesilani packetu na nejnizsi urovni.
     * Jde o zasah mimo protokol BaseProtocol.cpp primo do fyz. periferie.
     */
    void WirelessProtocol::send_pckt(uint8_t * data, uint16_t data_len){
    	_wpckt->send_pckt(data, data_len);
    }

#endif


