#ifndef _BYZANCE_CORE_H
#define _BYZANCE_CORE_H

#include "mbed.h"
#include "rtos.h"

//#include "ByzanceDebug.h"

#include "ByzanceAnalogInputRegistration.h"
#include "ByzanceDigitalInputRegistration.h"
#include "ByzanceMessageInputRegistration.h"

#include "ByzanceSerializer.h"
#include "ByzanceParser.h"
#include "ByzanceMacros.h"

#include "byzance_config.h"

#include "MqttBuffer.h"

#include <vector>
#include <string>


/*
 * TODO předělat
 */
typedef enum
{
	BYZANCE_OK						= 0x00, // vsechno v pohode
	BYZANCE_IP_ERROR				= 0x01, // nepodarilo se pripojit k TCP/IP socketu brokeru
	BYZANCE_MQTT_CONNECTION_ERROR	= 0x02, // nepodarilo se neco s MQTT brokerem
	BYZANCE_MQTT_SUBSCRIBE_ERROR	= 0x03, // nepodril se subscribe na nektery topic
	BYZANCE_MQTT_CREDENTIAL_ERROR	= 0x04, // chybne uzivatelske udaje MQTT brokeru
	BYZANCE_LINKED_DOWN				= 0x05, // chybne uzivatelske udaje MQTT brokeru
	BYZANCE_INVALID_INTERFACE		= 0x06, // interface je neco jineho, nez wifi nebo ethernet
	BYZANCE_GENERAL_ERROR			= 0xFF	// vseobecna chyba syntaxe
} Byzance_Err_TypeDef;

#define BYZANCE_NAME				(char)	'V'
#define BYZANCE_VERSION_MAJOR		(uint8_t)0
#define BYZANCE_VERSION_MINOR		(uint8_t)0
#define BYZANCE_VERSION_PATCH		(uint8_t)1

/*
 * TODO: následující položky by tu neměly být
 */
#define SGN_MAIN_BTN				(0x01)
#define SGN_MAIN_SENDER				(0x02)

#define SGN_SENDER_SPI_ISR_RX			(0x01)
#define SGN_SENDER_SPI_ISR_TX			(0x02)

class ByzanceDigitalInputRegistration;
class ByzanceAnalogInputRegistration;
class ByzanceMessageInputRegistration;
class ByzanceSerializer;

class Sender;

class ByzanceCore {
public:

	static void ticker_call(void);
	static void idle_hook(void);

	/*
	 * Outputs functions
	 */
    static void digital_output_set_value(const char *name, bool value);
    static void analog_output_set_value(const char *name, float value);
    static void message_output_set_value(const char *name, ByzanceSerializer* serializer);
  
    /*
     * Byzance registrations
     */
    static void add_digital_input_registration(ByzanceDigitalInputRegistration *registration);
    static void add_analog_input_registration(ByzanceAnalogInputRegistration *registration);  
    static void add_message_input_registration(ByzanceMessageInputRegistration *registration);
    
    /*
     * Byzance vectors
     */
    static std::vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static std::vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static std::vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;

    /*
     * LED SYS
     */
  /*  static PwmOut		*_ledSys;
    static uint8_t		_led_sys_speed;
    static float		_led_sys_intensity;
    static bool			_led_sys_direction;
*/
    static char			*_fullID;

    // TODO: docasne public, pak to ale bude asi protected
    static Sender		* _sender;

    /*
     * Load of MCU 0-100%
     */
    static uint8_t 		cpu_load;

    static Ticker		_ticker;

protected:

private:
    ByzanceCore() {};
    ~ByzanceCore() {};
};

#endif
