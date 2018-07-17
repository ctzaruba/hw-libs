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

	/**iButton Class
	 *
	 * This class manages the reader for iButton devices
	 * Authors: Andres Sosa and Martin Borysek
	 * iButton reader cables:
	 * white-> One wire pin
	 * gray-> Ground
	 * yellow->Common Cathode
	 * green-> Green LED anode
	 * brown-> Red LED Anode
	 * connect Plate directly to the digital pin and to 3v3 trough a pull up resistor 2.2k.
	 *
	 * \param reader		one wire pin
	 * \param led_grn		green led pin
	 * \param led_red		red led pin
	 *
	 */
	iButton(PinName reader, PinName led_grn = NC, PinName led_red = NC);

	/**
	 * Function to check if the reader is properly connected
	 */
	bool check_reader();
	void red_light();

	/**
	 * Function to be attached to another function that will be called when a iButton is found
	 */
	static void attach_button_found(void (*function)(char*));
	template<typename T>
	void attach_button_found(T *object, void (T::*member)(char*)) {
		_button_found_callback.attach(object, member);
	}

  private:

	DigitalOut	_led_red;
	DigitalOut	_led_grn;
	OneWire		_reader;

	int			_keyStatus=0;
	uint8_t		_present = 0;
	char		_code[32];
	char		_lastCode[32];
	uint8_t		_addr[8];

	Ticker		t;
	Timeout 	tBlock;

	static Callback<void(char*)> _button_found_callback;

	/**
	 * TODO: write description
	 */
	void check_button();


};


