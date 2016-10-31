#include "SerialProtocol.h"

#if defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_YODAG2)

    /**
     * Konstruktor tridy.
     *
	 * @param tx			Tx nozicka
	 * @param rx			Rx nozicka
	 * @param uiBaudrate	Baudova rychlost.
	 * @param dir			Direction pin pro prepinani Rx/Tx u RS485.
	 * @param psMyShortI	Pointer na ShortID daneho zarizeni.
     */
	SerialProtocol::SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, int16_t * psMyShortID){
		ByzanceLogger::debug("[SerialProtocol] Constructor.\n");

		_protocol 	= new ProtocolBase<SerialPckt>(psMyShortID);			// Instance obecne vrstvy protokolu.
    	_spckt		= new SerialPckt(tx, rx, uiBaudrate, dir);				// Vytvoreni HW instance s odesli/prijmi pckt.
    	_protocol->attach_bus(_spckt);										// Do obecneho protokolu pridam HW rozhrani.
    	_spckt->attach_working_pckt_buff(_protocol->get_working_buff());	// DO HW casti dam odkaz na buffer pro ukladani pcktu.
	};




    /**
     * Uzivatelska funkce pro odesilani dat
     *
   	 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param ulLength 		Delka odesilanych dat.
	 * @param usShortID 	Adresa, kam maji byt data dorucena.
     */
	uint8_t SerialProtocol::send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id){
    	return _protocol->send_data(data, data_len, dest_short_id);
    }



	/**
	 * Zajisti odeslani binarky ulozene v externi FLASH pameti Yody do device.
	 * Staci zavolat a fce se o cele postara.
	 *
	 * @param uiLength		Delka binarky v Bytech.
	 * @param usShortID		Short ID device kam ma byt binarka dorucena.
	 */
#if defined(TARGET_BYZANCE_YODAG2)
	uint8_t SerialProtocol::send_bin(uint32_t bin_len, int16_t dest_short_id, DataTypes binary_type){
    	//return _protocol->send_bin(bin_len, dest_short_id, binary_type);
		return 0;
    }

	void SerialProtocol::attach_ext_mem(ExtMem * extmem){
		_protocol->attach_ext_mem(extmem);
	}
#endif



    /**
     * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
     */
    void SerialProtocol::state_machine(void){
    	_protocol->state_machine();	// Nizsi vrstvy protokolu.
    }

	/**
	 * Je protokol pripraven k odesilani dat?
	 */
    bool SerialProtocol::is_ready(void){
    	return _protocol->is_ready();
    }

    ProtocolBase<SerialPckt> * SerialProtocol::get_base(void){
    	return _protocol;
    }

    /**
     * Pristup k low level odesilani packetu na nejnizsi urovni.
     * Jde o zasah mimo protokol BaseProtocol.cpp primo do fyz. periferie.
     */
    void SerialProtocol::send_pckt(uint8_t * data, uint16_t data_len){
    	_spckt->send_pckt(data, data_len);
    }

#endif





