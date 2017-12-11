#ifndef MQTTINFO_H
#define MQTTINFO_H

#include "mbed.h"
#include "ByzanceCore.h"

#include "ExtMem.h"
#include "ByzanceLogger.h"
#include "extmem_config.h"
#include "picojson.h"
#include "error_codes.h"
#include "EthernetInterface.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_wifi_credentials.h"
#include "struct_worker_result.h"
#include "support_functions.h"
#include "Console.h"
#include "BinManager.h"
#include "Configurator.h"
#include "MqttManager.h"

/** 
* \class MQTTInfo 
* \brief brief TO DO 
*
* Long description TO DO 
*/
class MQTTInfo {

public:

    /** Init
     *
     * TODO add long description
     *
     * @param json_outcomming TODO doplnit
     */
	static void		init(picojson::object* json_outcomming);

	static void		init_itf(NetworkInterface* itf);

	/** Process
     *
     * TODO add long description
     *
     * @param json_data_incomming TODO doplnit
     * @param subtopic_incomming TODO doplnit
     */
	static void		process(picojson::value& json_data_incomming, string& subtopic_incomming);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param worker_result TODO doplnit
     */
	static void 	attach_done(void (*function)(worker_result*));

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param worker_result TODO doplnit
     */
	template<typename T>
	static void 	attach_done(T *object, void (T::*member)(worker_result*));
   
protected:

	static NetworkInterface*	_itf;

	static worker_result		_result;

	static Callback<void(worker_result*)>	_req_done;

private:
    
    MQTTInfo() {};
    ~MQTTInfo() {};
};

#endif /* MQTTINFO_H */
