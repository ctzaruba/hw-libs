#if defined(TARGET_BYZANCE_YODAG2)

#ifndef ESP8266_H
#define ESP8266_H

#include "mbed.h"

#include "Byzance_YODAG2.h"
#include "ByzanceLogger.h"
#include "extmem_config.h"
#include "byzance_config.h"

class ESP8266{

public:

	static void	init(int baud=115200);

	static void run();
	static void stop();

	static uint32_t get_stack_size(void);
	static uint32_t get_free_stack(void);
	static uint32_t get_used_stack(void);
	static uint32_t get_max_stack(void);

	static char read(char* buffer, uint32_t len);
	static char write(char* buffer, uint32_t len);
	static char command(char* buffer, uint32_t len);
   
protected:

	/*
	 * Thread pointers
	 */
	static Thread	*_thread_communication;

	/*
	 * Thread functions
	 */
	static void thread_communication();

	static void wifi_received_char();

private:
    
    ESP8266() {};
    ~ESP8266() {};
};

#endif /* ESP8266_H */

#endif /* defined(TARGET_BYZANCE_YODAG2) */
