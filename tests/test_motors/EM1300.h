/*
 * EM1300.h
 *
 *  Created on: 21. 6. 2018
 *      Author: martin
 */

#ifndef EM1300_H_
#define EM1300_H_
#include "mbed.h"
#include "InterruptLogger.h"
#include "platform/mbed_critical.h"
typedef struct barcode {
	char code[64];
	uint8_t len;

	bool operator==(const barcode& a) const {
		if (len != a.len) {
			return false;
		}
		if (memcmp(code, a.code, len) != 0) {
			return false;
		}
		return true;
	}

	barcode &operator=(const barcode & a) {
		len = a.len;
		memcpy(code, a.code, 64);
		return *this;
	}
} barcode_t;

enum EM1300State {
	EM1300_NO_ERROR = 0,
	EM1300_CONFIGURED = 1,
	EM1300_CONFIGURATION_TIMEOUT,
	EM1300_WAITING_FOR_REPLY,
	EM1300_SENDING_CONFIG
};

class EM1300 {
public:
	EM1300(PinName tx, PinName rx) {
		_timeout_val = 50.0 / ((float) 115200.0);
		//printf("timeout val is %f\n",_timeout_val);
		_serial = new RawSerial(tx, rx, 9600);
		_term_counter = 0;
		const uint8_t configuration_sentence[] = "$$$$"	//programming on
						"#99900030;"//factory default
						"#99902111;"//baudrate 115200
						"#99900114;"//continous mode
						"#99900167;#99900000;#99900000;#99900000;"//Timeout between Decodes to 0-0-0
						"#99900151;#99900000;#99900000;#99900000;"//Interval Length to 0-0-0
						"%%%%\0";//programming off

		Timer rec_timer;

		//write configuration sentence on 9600
		_configuration_state = EM1300_WAITING_FOR_REPLY;
		_serial->attach(callback(this, &EM1300::_char_recieved));
		for (uint16_t i = 0; i < sizeof(configuration_sentence) - 1; i++) {
			while (!_serial->writeable())
				;
			_serial->putc(configuration_sentence[i]);
		}
		rec_timer.reset();
		rec_timer.start();

		//wait for reply or timeout
		while (_configuration_state != EM1300_CONFIGURED) {
			if (rec_timer.read_ms() > 500) {
				//InterruptLogger::log("EM1300","configuration timeout\n");
				_configuration_state = EM1300_CONFIGURATION_TIMEOUT;
				break;
			}
		}

		//try it on 115200 if necessary
		_serial->baud(115200);
		if (_configuration_state != EM1300_CONFIGURED) {//not configured on 9600, try it on baudrate
			_configuration_state = EM1300_WAITING_FOR_REPLY;

			//write configuration sentence on 115200
			for (uint16_t i = 0; i < sizeof(configuration_sentence) - 1; i++) {
				while (!_serial->writeable())
					;
				_serial->putc(configuration_sentence[i]);
			}

			//wait for reply or timeout
			rec_timer.reset();
			rec_timer.start();
			while (_configuration_state != EM1300_CONFIGURED) {
				if (rec_timer.read_ms() > 200) {
					_configuration_state = EM1300_CONFIGURATION_TIMEOUT;
					break;
				}
			}

			//check state
			if (_configuration_state == EM1300_CONFIGURED) {
				//printf("configured on 115200\n");
			} else {
				//printf("not configured\n");
			}
		} else {
			//printf("configured on 9600\n");
		}

		_receiving = false;
		_row = NULL;

	}

	void attach_new_barcode_cb(Callback<void(void)> func) {
		_new_bc_cb = callback(func);
	}

	barcode_t* get_next() {
		osEvent evt = _buffer.get(0);
		if (evt.status == osEventMail) {
			return (barcode_t*) evt.value.p;
		}
		return NULL;
	}

	void delete_code(barcode_t* p) {
		_buffer.free(p);
	}

	static void print_bc(char *ps, barcode_t *p) {
		for (uint8_t i = 0; i < p->len; i++) {
			sprintf(ps + i, "%c", p->code[i]);
		}
		sprintf(ps + p->len, "\0");
	}

	EM1300State LED_sleep(bool status) {
		const uint8_t sleeping_sentence[] = "$$$$#99900102;%%%%\0";	//LED off
		const uint8_t wakeup_sentence[] = "$$$$%%%%\0";	//LED off

		// Change sleep mode if and only if device is configured
		if (_configuration_state != EM1300_CONFIGURED){
			return _configuration_state;
		}

		if (status == true) {
			for (uint16_t i = 0; i < sizeof(sleeping_sentence) - 1; i++) {
				while (!_serial->writeable());
				_serial->putc(sleeping_sentence[i]);
			}
		} else {
			for (uint16_t i = 0; i < sizeof(wakeup_sentence) - 1; i++) {
				while (!_serial->writeable())
					;
				_serial->putc(wakeup_sentence[i]);
			}
		}
		return EM1300_NO_ERROR;
	}

	EM1300State get_state() {
		return _configuration_state;
	}

	static bool is_ean8(barcode_t *bc) {
		if (bc->len != 8) {
			return false;
		}
		for (int i = 0; i < 8; i++) {
			if (bc->code[i] < '0' || bc->code[i] > '9') {
				return false;
			}
		}
		return true;
	}

	static bool ean8_checksum(barcode_t *bc) {
		if (!is_ean8(bc)) {
			return false;
		}

		int sum_odd = 0, sum_even = 0;
		for (int i = 6; i >= 0; i--) {
			if (i & 0x01) {
				sum_even += bc->code[i] - '0';
			} else {
				sum_odd += bc->code[i] - '0';
			}

		}
		int check = (10 - (3 * sum_odd + sum_even) % 10) % 10;
		if (check + '0' == bc->code[7]) {
			return true;
		}
		return false;
	}

protected:
	RawSerial *_serial;
	Timeout _timeout;
	Mail<barcode_t, 5> _buffer;
	barcode_t* _row;
	bool _receiving;
	float _timeout_val;
	Callback<void(void)> _new_bc_cb;
	int _term_counter;

	volatile EM1300State _configuration_state;

	void _timeout_cb() {
		//_serial->detach();

		if (_row != NULL) {
			_buffer.put(_row);

			//call callback to upper layer
			if (_new_bc_cb) {
				_new_bc_cb.call();
			}
		}
		_receiving = false;
		//_serial->attach(callback(this,&EM1300::_char_recieved));
	}

	void _char_recieved() {
		char tmp = _serial->getc();
		//process configuration reply
		if (_configuration_state == EM1300_WAITING_FOR_REPLY) {
			if (tmp == '^') {
				_term_counter++;
			}
			if (_term_counter == 4) {
				//InterruptLogger::log("EM1300","configured\n");
				_configuration_state = EM1300_CONFIGURED;
			}
			return;
		}

		//check if configured
		if (_configuration_state != EM1300_CONFIGURED) {
			return;
		}

		//if not receving
		if (!_receiving) {
			_row = _buffer.calloc();	//alloc and clear new row
			_receiving = true;			//set receiving flag
		}
		//if row is allocated right
		if (_row != NULL) {
			if (_row->len < sizeof(_row->code)) {
				_row->code[_row->len] = tmp;
				_row->len++;
			}
		}
		//attach timeout
		_timeout.attach(callback(this, &EM1300::_timeout_cb), _timeout_val);
	}

};

#endif /* EM1300_H_ */
