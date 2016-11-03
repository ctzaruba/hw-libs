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

		_protocol 	= new ProtocolBase<SerialPckt>();			// Instance obecne vrstvy protokolu.
    	_spckt		= new SerialPckt(tx, rx, uiBaudrate, dir);				// Vytvoreni HW instance s odesli/prijmi pckt.
    	_protocol->attach_bus(_spckt);										// Do obecneho protokolu pridam HW rozhrani.
    	_protocol->attach_my_short_id(psMyShortID);							// Prihodim odkaz na Short ID.
    	_spckt->attach_working_pckt_buff(_protocol->get_working_buff());	// DO HW casti dam odkaz na buffer pro ukladani pcktu.
	};




    /**
     * Uzivatelska funkce pro odesilani dat
     *
   	 * @param pucData 		Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param ulLength 		Delka odesilanych dat.
	 * @param usShortID 	Adresa, kam maji byt data dorucena.
     */
	int16_t SerialProtocol::send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack){
    	return _protocol->send_data(data, data_len, dest_short_id, multiple, need_ack);
    }




    /**
     * Externe periodicky volana funkce. Jeji volani zajisti chod protokolu.
     */
   /* void SerialProtocol::state_machine(void){
    	_protocol->state_machine();	// Nizsi vrstvy protokolu.
    }*/

	/**
	 * Je protokol pripraven k odesilani dat?
	 */
    bool SerialProtocol::is_ready(void){
    	//return _protocol->is_ready();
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





