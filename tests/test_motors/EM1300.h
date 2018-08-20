/*
 * EM1300.h
 *
 *  Created on: 21. 6. 2018
 *      Author: martin
 */
#include "mbed.h"
#ifndef EM1300_H_
#define EM1300_H_

typedef struct barcode {
	char code[64];
	uint8_t len;

    bool operator==(const barcode& a) const
	{
    	if(len != a.len){
    		return false;
    	}
    	if(memcmp(code,a.code,len) != 0){
    		return false;
    	}
    	return true;
	}

    barcode &operator=(const barcode & a)
    {
        len=a.len;
        memcpy(code,a.code,64);
        return *this;
    }
} barcode_t;



class EM1300{
public:
	EM1300(PinName tx, PinName rx, int baudrate = 9600){
		_timeout_val = 50.0/((float)baudrate);
		printf("timeout val is %f",_timeout_val);
		_serial = new Serial(tx,rx,baudrate);
		_serial->attach( callback(this,&EM1300::_char_recieved) );
		_receiving = false;
		_row = NULL;
	}

	void attach_new_barcode_cb(Callback<void(void)> func){
		_new_bc_cb = callback(func);
	}

	barcode_t* get_next(){
        osEvent evt = _buffer.get(0);
        if (evt.status == osEventMail) {
        	return (barcode_t*)evt.value.p;
        }
        return NULL;
	}

	void delete_code(barcode_t* p){
		_buffer.free(p);
	}

	static void print_bc(char *ps, barcode_t *p){
		for(uint8_t i = 0; i < p->len; i++){
			sprintf(ps+i,"%c",p->code[i]);
		}
		sprintf(ps+p->len,"\0");
	}

	static bool is_ean8(barcode_t *bc){
		if(bc->len != 8){
			return false;
		}
		for(int i = 0; i < 8; i++){
			if( bc->code[i] < '0' || bc->code[i] > '9' ){
				return false;
			}
		}
		return true;
	}

	static bool ean8_checksum(barcode_t *bc){
		if( !is_ean8(bc) ){
			return false;
		}

		int sum_odd=0, sum_even=0;
		for(int i = 6; i >= 0; i--){
			if(i & 0x01){
				sum_even += bc->code[i] - '0';
			}else{
				sum_odd += bc->code[i] - '0';
			}

		}
		int check = ( 10 - (3*sum_odd + sum_even)%10 )%10;
		if(check + '0' == bc->code[7]){
			return true;
		}
		return false;
	}

protected:
	Serial *_serial;
	Timeout _timeout;
	Mail<barcode_t,5> _buffer;
	barcode_t* _row;
	bool _receiving;
	float _timeout_val;
	Callback<void(void)> _new_bc_cb;

	void _timeout_cb(){
		//_serial->detach();
		_receiving = false;
		if(_row != NULL){
			_buffer.put(_row);

			//call callback to upper layer
			if(_new_bc_cb){
				_new_bc_cb.call();
			}
		}

		//_serial->attach(callback(this,&EM1300::_char_recieved));
	}

	void _char_recieved(){
		char tmp = _serial->getc();

		//if not receving
		if(!_receiving){
			_row = _buffer.calloc();	//alloc and clear new row
			_receiving = true;			//set receiving flag
		}
		//if row is allocated right
		if(_row != NULL){
			if( _row->len < sizeof(_row->code) ){
				_row->code[_row->len]=tmp;
				_row->len++;
			}
		}
		//attach timeout
		_timeout.attach(callback(this,&EM1300::_timeout_cb),_timeout_val);
	}



};



#endif /* EM1300_H_ */
