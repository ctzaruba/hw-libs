#ifndef MQTTSETTINGS_H
#define MQTTSETTINGS_H

#include "mbed.h"

#include "IODA_general.h"
#include "ByzanceLogger.h"
#include "MQTTClient.h"
#include "extmem_config.h"
#include "picojson.h"
#include "error_codes.h"
#include <stdlib.h> /* strtol */
#include "struct_mqtt.h"
#include "struct_wifi_credentials.h"
#include "struct_worker_result.h"
#include "Console.h"

/**
* \class MQTTSettings 
* \brief brief TO DO 
*
* Long description TO DO 
*/
class MQTTSettings {

public:

    /** TODO add brief
     *
     * TODO add long description
     *
     * @param json_outcomming TODO doplnit
     *
     */
	static void		init(picojson::object* json_outcomming);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param json_data_incomming TODO doplnit
     * @param subtopic_incomming TODO doplnit
     *
     */
	static void		process(picojson::value& json_data_incomming, string& subtopic_incomming);

	/** TODO add brief
	 *
	 * TODO add long description
	 *
	 * @param worker_result TODO doplnit
	 *
	 */
	static void attach_done(void (*function)(worker_result*));

    /** TODO add brief
	 *
	 * TODO add long description
	 *
	 * @param worker_result TODO doplnit
	 *
	 */
	template<typename T>
	static void attach_done(T *object, void (T::*member)(worker_result*));

protected:

	static worker_result		_result;

	static Callback<void(worker_result*)> _req_done;

private:
    
    MQTTSettings() {};
    ~MQTTSettings() {};
};

#endif /* MQTTSETTINGS_H */
