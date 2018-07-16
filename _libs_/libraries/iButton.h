#include "OneWire.h"

#include "byzance_debug.h"
#include "ByzanceLogger.h"

typedef enum : int {
	IBUTTON_OK			= 0,
	IBUTTON_CRC_FAIL	= 1,
	IBUTTON_ADDR_FAIL	= 2
} ibutton_error_t;

class iButton {

  public:

	/** TODO: add name
	 *
	 * TODO: add description
	 *
	 * \param pin		one wire pin
	 * \param green		green led pin
	 * \param red		red led pin
	 *
	 */
	iButton(PinName pin, PinName green = NC, PinName red = NC);

	/**
	 * TODO: add some description
	 */
	void check_reader();

	/**
	 * TODO: add some description
	 */
	static void attach_button_found(void (*function)(char*));

	/**
	 * TODO: add some description
	 */
	template<typename T>
	void attach_button_found(T *object, void (T::*member)(char*)) {
		_button_found_callback.attach(object, member);
	}

  private:
	//PinName _pin, _green, _red;
	DigitalOut _led_red;
	DigitalOut _led_grn;
	OneWire _reader;

	int _keyStatus=0;
	uint8_t _present = 0;
	char _code[32];
	uint8_t _addr[8];

	Ticker t;

	static Callback<void(char*)> _button_found_callback;


	 void callBack();
	 void getKeyCode();

	 void check_button();


};


