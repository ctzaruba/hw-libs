#include "Dali.h"

REGISTER_DEBUG(Dali);


Dali::Dali(PinName RX, PinName TX):_rx_int(RX),_out(TX){
	_rx_int.fall(callback(this,&Dali::_recv_fall));
	_rx_int.rise(callback(this,&Dali::_recv_rise));
	_transmitting=false;
	_recv=0x00;
	_recv_cnt=0x00;
}

/**
 * Send command to specific short or broadcast address.
 *
 * @param addr short/broadcast/group address
 * @param command to send
 */
void Dali::send(uint8_t addr, uint8_t cmd){
	_transmitting=true;
	_write_bit(1);
	_write_byte(addr);
	_write_byte(cmd);
	_out=DALI_1;
	wait_us(600);
	_transmitting=false;
	_recv_cnt=0;
	_last_state=0;
	_recv_state=2;
	_mask = 0x80;
	_recv_bits=0;
	_recv=0;
	_recieving=true;
}

/**
 * Init and assign short addresses.
 */
void Dali::init() {
	long low_longadd = 0x000000;
	long high_longadd = 0xFFFFFF;
	long longadd = (long)(low_longadd + high_longadd) / 2;
	uint8_t highbyte;
	uint8_t middlebyte;
	uint8_t lowbyte;
	uint8_t short_add = 0;
	uint8_t cmd2;

	ThisThread::sleep_for(10);
	send(BROADCAST_C, RESET);
	ThisThread::sleep_for(10);
	send(BROADCAST_C, RESET);
	ThisThread::sleep_for(10);
	send(BROADCAST_C, OFF_C);
	ThisThread::sleep_for(10);
	send(0b10100101, 0b00000000); //initialise
	ThisThread::sleep_for(10);
	send(0b10100101, 0b00000000); //initialise
	ThisThread::sleep_for(10);
	send(0b10100111, 0b00000000); //randomise
	ThisThread::sleep_for(10);
	send(0b10100111, 0b00000000); //randomise

	__TRACE("Searching for long addresses:\n");

	while (longadd <= 0xFFFFFF - 2 and short_add <= 64) {
		while ((high_longadd - low_longadd) > 1) {

			_split_add(longadd, highbyte, middlebyte, lowbyte); //divide 24bit adress into three 8bit adresses
			ThisThread::sleep_for(10);
			send(0b10110001, highbyte); //search HB
			ThisThread::sleep_for(10);
			send(0b10110011, middlebyte); //search MB
			ThisThread::sleep_for(10);
			send(0b10110101, lowbyte); //search LB
			ThisThread::sleep_for(10);
			send(0b10101001, 0b00000000); //compare


			if (recieve() == -1)
			{
				__TRACE("low\n");
				low_longadd = longadd;
			}
			else
			{
				__TRACE("high\n");
				high_longadd = longadd;
			}

			longadd = (low_longadd + high_longadd) / 2; //center

			__TRACE("DEC: %d\n",longadd+1);
		} // second while


		if (high_longadd != 0xFFFFFF)
		{
			_split_add(longadd + 1, highbyte, middlebyte, lowbyte);
			send(0b10110001, highbyte); //search HB
			ThisThread::sleep_for(10);
			send(0b10110011, middlebyte); //search MB
			ThisThread::sleep_for(10);
			send(0b10110101, lowbyte); //search LB
			ThisThread::sleep_for(10);
			send(0b10110111, 1 + (short_add << 1)); //program short adress
			ThisThread::sleep_for(10);
			send(0b10101011, 0b00000000); //withdraw
			ThisThread::sleep_for(10);
			send(1 + (short_add << 1), ON_C);
			ThisThread::sleep_for(1000);
			send(1 + (short_add << 1), OFF_C);
			ThisThread::sleep_for(10);
			short_add++;

			__INFO("Assigning a short address\n");

			high_longadd = 0xFFFFFF;
			longadd = (low_longadd + high_longadd) / 2;

		} else {
			__TRACE("End\n");

		}
	} // first while


	send(0b10100001, 0b00000000);  //terminate
	send(BROADCAST_C, OFF_C);  //broadcast on
}

void Dali::_write_byte(uint8_t b){
	for(int i = 7; i >= 0; i--){
		_write_bit((b>>i)&0x01);
	}
}

void Dali::_write_bit(bool bit){
	if(bit){
		_out=DALI_0;
		wait_us(416);
		_out=DALI_1;
		wait_us(416);
	}else{
		_out=DALI_1;
		wait_us(416);
		_out=DALI_0;
		wait_us(416);
	}
}

void Dali::_recv_bit(bool bit){

	if( _recv_bits != 0){	//exclude start bit
		if(bit){
			_recv |= _mask;
			__TRACE("1\n");
		}else{
			__TRACE("0\n");
		}
		_mask = _mask>>1;
	}
	_recv_bits++;
	if(_recv_bits==9){	//8bits + start bit
		__TRACE("received %d\n",_recv);
		_recieving=false;
	}

}

int Dali::recieve(){
	Timer tim;
	tim.start();
	while(_recieving){
		if(tim.read_ms() > 100){
			__TRACE("recv timeout\n");
			return -1;	//timeout
		}
		ThisThread::sleep_for(10);
	}
	__TRACE("recieved %d\n",_recv);
	return _recv;
}

#define DALI_PERIOD 625
void Dali::_recv_rise(){
	//we received space
	if(_transmitting){
		return;
	}
	if(_recv_cnt==0){
		_recv_timer.reset();
		_recv_timer.start();
		_recv_cnt++;
		//return;
	}

	uint32_t tim_val = _recv_timer.read_us();
	_recv_timer.reset();
	switch(_recv_state){
	case 0:	//last recv was 1 - waiting for short or long pulse
		__TRACE("e1\n");		//pulse is only in _recv_fall - error
		if(tim_val<DALI_PERIOD){
			_recv_state=1;	//short pulse go to state 1
		}else{
			_recv_state=2;	//long pulse - go to state 2
		}
		break;
	case 1:	//waiting for short short space
		if(tim_val<DALI_PERIOD){	//recv short space - go back to state 0
			_recv_state=0;
		}else{
			__TRACE("e2\n");			//long space when short expected
		}
		break;
	case 2:	//last recv was 0 - waiting for short or long space
		//__TRACE("0");
		if(tim_val<DALI_PERIOD){
			_recv_bit(1);
			_recv_state=3;	//short space go to state 3
		}else{
			_recv_bit(0);
			_recv_state=0;	//long space - go to state 0
		}
		break;
	case 3:	//waiting for short pulse
		__TRACE("e3\n");	//no pulse available here
		if(tim_val<DALI_PERIOD){	//recv short pulse - go back to state 2
			_recv_state=2;
		}else{
			//__TRACE("e3\n");
		}
		break;
	}
	_last_state=1;
}

void Dali::_recv_fall(){
	if(_transmitting){
		return;
	}
	if(_recv_cnt==0){
		_recv_timer.reset();
		_recv_timer.start();
		_recv_cnt++;
		//return;
	}
	uint32_t tim_val = _recv_timer.read_us();
	_recv_timer.reset();
	switch(_recv_state){
	case 0:	//last recv was 1 - waiting for short or long pulse
		if(tim_val<DALI_PERIOD){
			_recv_bit(0);
			_recv_state=1;	//short pulse go to state 1
		}else{
			_recv_bit(1);
			_recv_state=2;	//long pulse - go to state 2
		}
		break;
	case 1:	//waiting for short short space
		__TRACE("e4\n");	//space not avalable here
		if(tim_val<DALI_PERIOD){	//recv short space - go back to state 0
			_recv_state=0;
		}else{
		}
		break;
	case 2:	//last recv was 0 - waiting for short or long space
		__TRACE("e5");
		if(tim_val<DALI_PERIOD){
			_recv_state=3;	//short space go to state 3
		}else{
			_recv_state=0;	//long space - go to state 0
		}
		break;
	case 3:	//waiting for short pulse
		if(tim_val<DALI_PERIOD){	//recv short pulse - go back to state 2
			_recv_state=2;
		}else{
			__TRACE("e6\n");		//shor requred but long recvd
		}
		break;
	}
	_last_state=0;
	_recv_cnt++;
}

void Dali::_split_add(long input, uint8_t &highbyte, uint8_t &middlebyte, uint8_t &lowbyte)
{
	highbyte = input >> 16;
	middlebyte = input >> 8;
	lowbyte = input;
}
