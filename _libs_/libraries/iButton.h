#include "OneWireInterface.h"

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
	 * Authors: Andres Sosa and Martin Borysek, David Kopecky
	 * iButton reader cables:
	 * white-> One wire pin
	 * gray-> Ground
	 * yellow->Common Cathode
	 * green-> Green LED anode
	 * brown-> Red LED Anode
	 * connect Plate directly to the digital pin and to 3v3 trough a pull up resistor 2.2k.
	 * \param readerIn		one wire pin
	 * \param led_grn		green led pin
	 * \param led_red		red led pin
	 *
	 */

	iButton(PinName reader, PinName led_grn, PinName led_red);


	 /**
	  * Constructor used for optocoupled wiring of iButton based on schema described in youtrack HW-1211
	  *
	  * \param readerIn		one wire pin IN (data from reader)
	  * \param readerOut		one wire pin OUT (data to reader)
	  * \param led_grn		green led pin
	  * \param led_red		red led pin
	  *
	  */
	iButton(PinName readerIn, PinName readerOut, PinName led_grn, PinName led_red);

	/**
	 * Function to check if the reader is properly connected
	 */
	bool check_reader();
	void red_light();

	/**
	 * Function to be attached to another function that will be called when a iButton is found
	 */
	void attach_button_found(void (*function)(char*));
	//template<typename T>
	void attach_button_found(Callback<void(char*)> func) {
		_button_found_callback = callback(func);
	}

  private:

	DigitalOut	_led_red;
	DigitalOut	_led_grn;
	OneWireInterface  *_reader;

	int			_keyStatus=0;
	uint8_t		_present = 0;
	char		_code[32];
	char		_lastCode[32];
	uint8_t		_addr[8];

	Ticker		t;
	Timeout 	tBlock;

	Callback<void(char*)> _button_found_callback;

	/**
	 * TODO: write description
	 */
	void check_button();


};


