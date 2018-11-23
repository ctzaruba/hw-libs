#ifndef BYZANCE_REPORTER_H
#define BYZANCE_REPORTER_H

#include "picojson.h"
#include "ByzanceClient.h"
#include "enum_component.h"
#include "enum_binstate.h"

#include "ByzanceLogger.h"
#include "byzance_debug.h"

/**
* Enum description To Do 
*/
typedef enum {
	REPORT_EVENT_WELCOME
} event_t;

/**
* \class ByzanceReporter
* \brief brief TO DO.
*
* Long description To Do 
*/
class ByzanceReporter {
	public:
		
		/**
		* report
		*
		* \param
		*/
		static void report(event_t event);
		
		/**
		* report_state
		*
		* \param
		* \param 
		*/
		static void report_state(bin_component_t comp, char* state);

	protected:

		ByzanceReporter();
		~ByzanceReporter();

};

#endif /* BYZANCE_REPORTER_H */
