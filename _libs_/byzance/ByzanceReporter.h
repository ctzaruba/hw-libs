#ifndef BYZANCE_REPORTER_H
#define BYZANCE_REPORTER_H

#include "picojson.h"
#include "ByzanceClient.h"

typedef enum {
	REPORT_EVENT_WELCOME
} event_t;

class ByzanceReporter {
	public:

		static void report(event_t event);

	protected:

		ByzanceReporter();
		~ByzanceReporter();

};

#endif /* BYZANCE_REPORTER_H */
