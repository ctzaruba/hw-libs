#ifndef WORKER_THREAD_H
#define WORKER_THREAD_H

#include "mbed.h"

#include "ByzanceLogger.h"
                                                     
#ifndef WKTHREAD_DEBUGGING_LEVEL
#define WKTHREAD_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if WKTHREAD_DEBUGGING
	#if WKTHREAD_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define WKTHREAD_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define WKTHREAD_LOG(...);		{}
	#endif

	#if WKTHREAD_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define WKTHREAD_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define WKTHREAD_ERROR(...);		{}
	#endif

	#if WKTHREAD_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define WKTHREAD_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define WKTHREAD_WARNING(...);	{}
	#endif

	#if WKTHREAD_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define WKTHREAD_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define WKTHREAD_INFO(...);	{}
	#endif

	#if WKTHREAD_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define WKTHREAD_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define WKTHREAD_DEBUG(...);		{}
	#endif

	#if WKTHREAD_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define WKTHREAD_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define WKTHREAD_TRACE(...);		{}
	#endif

#else
	#define WKTHREAD_LOG(...);		{}
	#define WKTHREAD_ERROR(...);		{}
	#define WKTHREAD_WARNING(...);	{}
	#define WKTHREAD_INFO(...);		{}
	#define WKTHREAD_DEBUG(...);		{}
	#define WKTHREAD_TRACE(...);		{}
#endif

class WorkerThread {

	public:

		static void init();

		/*
		 * Stack getters
		 */
	    static uint32_t get_stack_size(void);
	    static uint32_t get_free_stack(void);
	    static uint32_t get_used_stack(void);
	    static uint32_t get_max_stack(void);
	    static Thread::State get_state(void);
	    static osPriority get_priority(void);

	protected:

		static Thread *_thread_worker;

	private:

		static void _thread_worker_function();

		/*
		 * Private constructor and destructor
		 */
		WorkerThread() {};
		~WorkerThread() {};
};

#endif
