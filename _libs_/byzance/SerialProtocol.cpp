#if BYZANCE_SUPPORTS_PROTOCOL

#include "SerialProtocol.h"

#if defined(TARGET_BYZANCE_BUSKITG2) || \
    defined (TARGET_BYZANCE_YODAG3E) || \
    defined(TARGET_BYZANCE_YODAG2)

    /**
     * Konstruktor tridy.
     *
	 * @param tx			Tx nozicka
	 * @param rx			Rx nozicka
	 * @param uiBaudrate	Baudova rychlost.
	 * @param dir			Direction pin pro prepinani Rx/Tx u RS485.
	 * @param psMyShortI	Pointer na ShortID daneho zarizeni.
     */
	SerialProtocol::SerialProtocol(PinName tx, PinName rx, uint32_t uiBaudrate, PinName dir, DeviceStateStructTypeDef * my_id){
		SERIAL_PROT_TRACE("[SerialProtocol] Constructor.\n");

		_protocol 	= new ProtocolBase<SerialPckt>(ITF_RS485);					// Instance obecne vrstvy protokolu.
    	_spckt		= new SerialPckt(tx, rx, uiBaudrate, dir);				// Vytvoreni HW instance s odesli/prijmi pckt.
    	_protocol->attach_bus(_spckt);										// Do obecneho protokolu pridam HW rozhrani.
    	_protocol->attach_my_short_id(my_id);								// Prihodim odkaz na Short ID.
    	_spckt->attach_working_pckt_buff(_protocol->get_working_buff());	// DO HW casti dam odkaz na buffer pro ukladani pcktu.
	};




    /**
     * Uzivatelska funkce pro odesilani dat
     *
   	 * @param data 				Pointer na odesilana data (musi byt v pameti po celou dobu odesilani)
	 * @param data_len 			Delka odesilanych dat.
	 * @param dest_short_id 	Adresa, kam maji byt data dorucena.
	 * @param dest_short_id		Data jsou csoucasti multitransakcniho prenosu.
	 * @param need_ack			Je vyzadaovana potvrzeni pres ACK.
     */
	int16_t SerialProtocol::send_data(uint8_t * data, uint16_t data_len, int16_t dest_short_id, bool multiple, bool need_ack, int16_t tx_id){
    	return _protocol->send_data(data, data_len, dest_short_id, multiple, need_ack, tx_id);
    }


    ProtocolBase<SerialPckt> * SerialProtocol::get_base(void){
    	return _protocol;
    }


#endif /* TARGETS DEFINED */

#endif /* BYZANCE_SUPPORTS_PROTOCOL */

