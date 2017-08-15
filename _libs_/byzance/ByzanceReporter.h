#ifndef BYZANCE_REPORTER_H
#define BYZANCE_REPORTER_H

#include "picojson.h"
#include "ByzanceClient.h"
#include "enum_component.h"
#include "enum_binstate.h"

typedef enum {
	REPORT_EVENT_WELCOME
} event_t;

class ByzanceReporter {
	public:

		static void report(event_t event);
		static void report_state(bin_component_t comp, bin_state_t state);

	protected:

		ByzanceReporter();
		~ByzanceReporter();

};

#endif /* BYZANCE_REPORTER_H */
