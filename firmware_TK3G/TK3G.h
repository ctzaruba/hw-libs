#ifndef TK3G_H
#define TK3G_H

#include "mbed.h"
#include "TCA6424A.h"

// https://stackoverflow.com/questions/523724/c-c-check-if-one-bit-is-set-in-i-e-int-variable
#define CHECK_BIT(var,pos) ((var) & (1<<(pos)))

#ifndef TK3G_DEBUGGING_LEVEL
#define TK3G_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if TK3G_DEBUGGING
	#if TK3G_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define TK3G_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define TK3G_LOG(...);		{}
	#endif

	#if TK3G_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define TK3G_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define TK3G_ERROR(...);		{}
	#endif

	#if TK3G_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define TK3G_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define TK3G_WARNING(...);	{}
	#endif

	#if TK3G_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define TK3G_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define TK3G_INFO(...);	{}
	#endif

	#if TK3G_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define TK3G_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define TK3G_DEBUG(...);		{}
	#endif

	#if TK3G_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define TK3G_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define TK3G_TRACE(...);		{}
	#endif

#else
	#define TK3G_LOG(...);		{}
	#define TK3G_ERROR(...);		{}
	#define TK3G_WARNING(...);	{}
	#define TK3G_INFO(...);		{}
	#define TK3G_DEBUG(...);		{}
	#define TK3G_TRACE(...);		{}
#endif

class TK3G {

	public:

		TK3G();
		~TK3G();
		int init();

		void measure_pins(char* resp);

		void read_dip(char* resp);

		void set_leds(char* vals);

	protected:

		void			_dut_usr(bool dir);

		unsigned char	_reverse(unsigned char b);

		DigitalIn*	_dip[6];
		DigitalOut*	_led[6];

		/*
		 * I2C expanders
		 */
		TCA6424A* i2c_exp1;
		TCA6424A* i2c_exp2;

	private:

};

#endif /* TK3G_H */
