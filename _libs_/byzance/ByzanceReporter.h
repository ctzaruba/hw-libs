#ifndef BYZANCE_REPORTER_H
#define BYZANCE_REPORTER_H

#include "picojson.h"
#include "ByzanceClient.h"
#include "enum_component.h"
#include "enum_binstate.h"

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#include "struct_resetsource.h"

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
		* @param event
		* @param confighash
		*/
		static void report(event_t event, uint32_t confighash, bool restored, struct_resetsource* reset_source, uint32_t cnt);
		
		/**
		* report_state
		*
		* @param comp
		* @param state
		*/
		static void report_state(bin_component_t comp, char* state);

	protected:

		ByzanceReporter();
		~ByzanceReporter();

};

#endif /* BYZANCE_REPORTER_H */
