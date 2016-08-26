/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   SerialPckt.h
 * Author: Viktor
 *
 * Created on 24. června 2016, 11:35
 */

#ifndef SERIALPCKT_H
#define SERIALPCKT_H

#define RS485_RX	(0)
#define RS485_TX	(1)


#include "mbed.h"
#include "ProtocolDefinitions.h"
#include "ProtocolTimeout.h"
#include "Protocol.h"
#include "ProtocolBasePckt.h"


class SerialPckt : public Serial{
protected:
	DigitalOut 					*_dir;
	IO_BYTE(DigitalOut 			*iopin;)
	ProtocolBasePckt 			_uBasePckt;


public:
	PcktStructTypeDef 			sPckt;
	ProtocolTimeout 			*pTout;
	volatile uint8_t			ucTxActive, ucState;


	/**
	 * Konstruktor tridy.
	 *
	 * @param tx			Tx nozicka
	 * @param rx			Rx nozicka
	 * @param tout			Pointer na instanci rozsireneho casovace.
	 * @param uiBaudrate	Baudova rychlost.
	 * @param dir			Direction pin pro prepinani Rx/Tx u RS485.
	 */
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, ProtocolTimeout *tout, PinName dir) : Serial(tx, rx){
		Serial::baud(uiBaudrate);
		Serial::attach(this, &SerialPckt::ISR, Serial::RxIrq);
		pTout = tout;
		_dir = new DigitalOut(dir, RS485_RX); // Pin Rx/Tx pro rs485

		IO_BYTE(iopin = new DigitalOut(X01, 0);)
	}

	/**
	 * Funkce pro odesilani dat (packetu) pres dane rozhrani.
	 * Tx ISR je problematicke.. featura seriovky writeable se nehodi, protoze hlasi volnou seriovku o jeden byte drive.
	 *
	 * @param pcData	Pointer na data (Byty), ktera maji byt odeslana.
	 * @param uiLength	Delka odesilanych dat (v Bytech)
	 */
	void SendPckt(uint8_t * pcData, uint16_t uiLength) {
		_dir->write(RS485_TX);
		for (uint16_t i = 0; i < uiLength; i++){
			Serial::putc((int)pcData[i]);
			while(Serial::writeable() == 0){};
		}
		wait_us(150);
		_dir->write(RS485_RX);
	}



	void ClearISRBuffer(void){
		// Oznacim pckt za prazdny a muzu sbirat dalsi data.
		_uBasePckt.clear();

		for (uint8_t var = 0; var < 5; var++) {
			IO_CLEAN(iopin->write(1));
			IO_CLEAN(iopin->write(0));
		}
	}


	/**
	 * Vyzvednu si data znak po znaku ze seriovky.
	 */
    void ISR(void){
    	IO_BYTE(iopin->write(1);)
    	//if((ucTxActive == 1) /*|| (ucState != 0)*/){
			// Vyzvednu znak a tim smazu HW ISR flag.
			if(_uBasePckt.add_byte(Serial::getc()) == 1){

				// Packet si ulozim.
				sPckt.NewBuffPtrISR->add(_uBasePckt.get_pckt());

				// Oznacim pckt za prazdny a muzu sbirat dalsi data.
				_uBasePckt.clear();
			}

			pTout->lRxTout = pTout->read_ms();
			IO_BYTE(iopin->write(0);)
		//	}
	}

};





#ifdef old_serial_pckt
// ROZSIRENA TRIDA Serial embedu
class SerialPckt : public Serial{
protected:
	DigitalOut *_dir;
	uint8_t ucChar;



public:
	PcktStructTypeDef sPckt;
	ProtocolTimeout *pTout;
	volatile uint8_t	ucTxActive, ucState;
	volatile uint8_t	ucBuffActive, ucSwitchTo;


	// Konstruktor tridy
	SerialPckt(PinName tx, PinName rx, uint32_t uiBaudrate, ProtocolTimeout *tout, PinName dir) : Serial(tx, rx){
		Serial::baud(uiBaudrate);
		Serial::attach(this, &SerialPckt::ISR, Serial::RxIrq);
		pTout = tout;
		_dir = new DigitalOut(dir, RS485_RX); // Pin Rx/Tx pro rs485

		sPckt.ucHwIsrEnable = 1;
	}



	/**
	 * Tx ISR je problematicke.. featura seriovky writeable se nehodi, protoze hlasi volnou seriovku o jeden byte drive.
	 */
	void SendPckt(uint8_t * pcData, uint16_t uiLength) {
	    /*char pucPole[250], pom[40], i;
		//printf("[SendPckt] Funkce tridy \"SerialPckt\" (%d, %d): %s (%d).\n\r", x,y, pcData, uiLength);
		if(ulStop2 == 255){
			BusDbg.printf("---- [RawData] 255\n\r", ulStop);
			return;
		}
		BusDbg.printf("---- [RawData] STOP=%d", ulStop);
		strcpy(pucPole, "---- [RawData] ");
		for(i = 0; i < uiLength; i++){
			sprintf(pom, "0x%02X, ", pcData[i]);
			strcat(pucPole, pom);
		}
		strcat(pucPole, "\n\r");
		BusDbg.printf(pucPole);*/



		_dir->write(RS485_TX);
		for (uint16_t i = 0; i < uiLength; i++){
			Serial::putc((int)pcData[i]);
			while(Serial::writeable() == 0){};
		}
		wait_us(150);
		_dir->write(RS485_RX);
	}



    void ISR(void){
    	//red = 1;

    	ucChar =  Serial::getc();  // Vyzvednu a tim smazu HW ISR flag



    	ucState = ((sPckt.pucRxBuffAll_Empty[0] == 1) && (ucBuffActive == 0)) ||
    			  ((sPckt.pucRxBuffAll_Empty[1] == 1) && (ucBuffActive == 1));

    	// Jsou oba buffery stale zabrane? Tj. StateMachine zadny neuvolnil v !dobe prepinani!.
    	if(ucState == 0){
       		// Podle uvolneneho bufferu prepnu na novy buffer.
    		if((sPckt.pucRxBuffAll_Empty[0] == 0) && (ucSwitchTo == 100)){
    			ucBuffActive = 0;	// Prehodim buffery az ted.
    			ucState = 1;	// Buffer je k dispozici pro dalsi zapis.
    			sPckt.usRxAckEveryCntr = 0;
    			sPckt.pucRxBuff = sPckt.pucRxBuffAll_Comm[ucBuffActive][sPckt.usRxAckEveryCntr];	// Prehodim si pointer na novy buffer.

    		}else if((sPckt.pucRxBuffAll_Empty[1] == 0) && (ucSwitchTo == 101)){
    			ucBuffActive = 1;	// Prehodim buffery az ted.
    			ucState = 1;	// Buffer je k dispozici pro dalsi zapis.
    			sPckt.usRxAckEveryCntr = 0;
    			sPckt.pucRxBuff = sPckt.pucRxBuffAll_Comm[ucBuffActive][sPckt.usRxAckEveryCntr];	// Prehodim si pointer na novy buffer.

    		}else{
    			return;
    		}
    	}

    	// Muzu prijimat dalsi znaky? Nebo cekam jsem visilac a cekam ACK?
    	if((ucTxActive == 1) || (ucState != 0)){

    		// Vyzvednu znak.
			sPckt.pucRxBuff[sPckt.ucRxCntr] = ucChar;

			// Posunu se odalsi znak, nebo inkrementuji pckt rx buffer
			if(sPckt.ucRxCntr < (PCKT_SIZE_ALL - 1)){
				sPckt.ucRxCntr++;
			}else{
				sPckt.usRxAckEveryCntr++;		// Posunu citac bufferu dal.

				// Pokud je prijmuto vsech N packetu, obslouzim je. Nebo pokud jde o ACK, pak staci 1 pck.
				if((sPckt.usRxAckEveryCntr == sPckt.usAckEveryN ) || (ucTxActive == 1)
						/*|| ((GetPcktCntAll(sPckt.pucRxBuffAll_Full[sPckt.usRxAckEveryCntr - 1]) < sPckt.usAckEveryN)
						&&	IsCrcOk((const volatile uint8_t*)sPckt.pucRxBuffAll_Full[sPckt.usRxAckEveryCntr - 1], PCKT_SIZE_ALL))*/){
					// Vymenim buffery (tj. ted prijimam do 0, zmenim na 1)
					if(ucBuffActive == 0){
						// Posl. davka muze byt mensi nez N, pamatuji si real. hodnotu citace
						sPckt.pucRxBuffAll_Full[0] = sPckt.usRxAckEveryCntr;

						// Do ted pouzivany buffer neni volny.
						sPckt.pucRxBuffAll_Empty[0] = 0;

						// Muzu vymenit za druhy bufer? Tj. je druhy volny?
						if(sPckt.pucRxBuffAll_Empty[1] == 1){
							ucBuffActive = 1;	// Prehodim buffery.
							ucSwitchTo = 0;
							sPckt.usRxAckEveryCntr = 0;
							sPckt.pucRxBuff = sPckt.pucRxBuffAll_Comm[ucBuffActive][sPckt.usRxAckEveryCntr];	// Prehodim si pointer na novy buffer.

						}else{
							ucBuffActive = 255;
							ucSwitchTo = 101;
						}
					}else{
						// Posl. davka muze byt mensi nez N, pamatuji si real. hodnotu citace
						sPckt.pucRxBuffAll_Full[1] = sPckt.usRxAckEveryCntr;

						// Do ted pouzivany buffer neni volny.
						sPckt.pucRxBuffAll_Empty[1] = 0;

						// Muzu vymenit za druhy bufer? Tj. je druhy volny?
						if(sPckt.pucRxBuffAll_Empty[0] == 1){
							ucBuffActive = 0;	// Prehodim buffery.
							ucSwitchTo = 0;
							sPckt.usRxAckEveryCntr = 0;
							sPckt.pucRxBuff = sPckt.pucRxBuffAll_Comm[ucBuffActive][sPckt.usRxAckEveryCntr];	// Prehodim si pointer na novy buffer.

						}else{
							ucBuffActive = 255;
							ucSwitchTo = 100;
						}
					}

					sPckt.ucRxCntr = 0;
					sPckt.ucHwIsrEnable = 0;
					sPckt.ucRxIsrFlag = 1;	// Nastavim flag, ze jsou data pripravena ke zpracovani
				}else{
					sPckt.pucRxBuff = sPckt.pucRxBuffAll_Comm[ucBuffActive][sPckt.usRxAckEveryCntr];	// Prehodim si pointer na novy buffer.
					sPckt.ucRxCntr = 0;			// Novy buffer zacnu plnit od pocatku.
				}
			}

			pTout->lRxTout = pTout->read_ms();
     	}
	//red = 0;

     }



};
#endif

#endif /* SERIALPCKT_H */

