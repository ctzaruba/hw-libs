/*
 * RMController.h
 *
 *  Created on: 17. 7. 2018
 *      Author: martin
 */

#ifndef RMCONTROLLER_H_
#define RMCONTROLLER_H_

enum{
	RMControllerONOFF = 0,
	RMControllerDOWN,
	RMControllerUP,
	RMControllerMAN,
	RMControllerXX
};

#define RM_NUM_OF_BUTTONS 5

class RMController{
public:
	RMController(PinName onoff,PinName down, PinName up, PinName man, PinName conn, PinName xx):rm_conn(conn)
	{
		rm_conn.rise(callback(this,&RMController::_rm_connected));
		rm_conn.fall(callback(this,&RMController::_rm_connected));
		if(!rm_conn.read()){
			_is_connected = true;
		}else{
			_is_connected = false;
		}

		_rm[RMControllerONOFF] = new InterruptIn(onoff);
		_rm[RMControllerDOWN] = new InterruptIn(down);
		_rm[RMControllerUP] = new InterruptIn(up);
		_rm[RMControllerMAN] = new InterruptIn(man);
		_rm[RMControllerXX] = new InterruptIn(xx);

		_rm[RMControllerONOFF]->rise( callback(this,&RMController::_onoff_rel) );
		_rm[RMControllerDOWN]->rise( callback(this,&RMController::_down_rel) );
		_rm[RMControllerUP]->rise( callback(this,&RMController::_up_rel) );
		_rm[RMControllerMAN]->rise( callback(this,&RMController::_man_rel) );
		_rm[RMControllerXX]->rise( callback(this,&RMController::_xx_rel) );

		_rm[RMControllerONOFF]->fall( callback(this,&RMController::_onoff_pushed) );
		_rm[RMControllerDOWN]->fall( callback(this,&RMController::_down_pushed) );
		_rm[RMControllerUP]->fall( callback(this,&RMController::_up_pushed) );
		_rm[RMControllerMAN]->fall( callback(this,&RMController::_man_pushed) );
		_rm[RMControllerXX]->fall( callback(this,&RMController::_xx_pushed) );

	}


	void attach_pushed(Callback< void(uint8_t)> func){
		_pushed_cb = func;
	}

	void attach_released(Callback< void(uint8_t)> func){
		_released_cb = func;
	}

	void attach_connected(Callback< void(bool)> func){
		_connected_cb = func;
	}

	bool is_connected(){
		return _is_connected;
	}

	bool get_state(uint8_t button){
		if(button >= RM_NUM_OF_BUTTONS ){
			printf("unknown button\n");
			return false;
		}
		return _rm[button]->read();
	}

	InterruptIn *_rm[RM_NUM_OF_BUTTONS];
	InterruptIn rm_conn;


protected:
	bool _is_connected;
	Callback<void(uint8_t)> _pushed_cb;
	Callback<void(uint8_t)> _released_cb;
	Callback<void(bool)> _connected_cb;

	void _common_rel(uint8_t button){
		if(_is_connected || button == RMControllerMAN){
			if(_released_cb){
				_released_cb.call(button);
			}
		}
	}

	void _common_pushed(uint8_t button){
		if(_is_connected || button == RMControllerMAN){
			if(_pushed_cb){
				_pushed_cb.call(button);
			}
		}
	}

	void _onoff_rel(){ _common_rel(RMControllerONOFF); };
	void _down_rel(){ _common_rel(RMControllerDOWN); };
	void _up_rel(){ _common_rel(RMControllerUP); };
	void _man_rel(){ _common_rel(RMControllerMAN); };
	void _xx_rel(){ _common_rel(RMControllerXX); };

	void _onoff_pushed(){ _common_pushed(RMControllerONOFF); };
	void _down_pushed(){ _common_pushed(RMControllerDOWN); };
	void _up_pushed(){ _common_pushed(RMControllerUP); };
	void _man_pushed(){ _common_pushed(RMControllerMAN); };
	void _xx_pushed(){ _common_pushed(RMControllerXX); };



	void _rm_connected(){
		if(rm_conn.read()){
			_is_connected = false;
		}else{
			_is_connected = true;
		}
		if(_connected_cb){
			_connected_cb.call(_is_connected);
		}
	}

};



#endif /* RMCONTROLLER_H_ */
