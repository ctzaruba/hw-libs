/*
 * DEFINITIONS
 */

// adresa, kde bude začínat samotný program
#ifndef APPLICATION_ADDRESS
#define APPLICATION_ADDRESS     ((uint32_t) 0x08010000)
#endif

#define DEBUG_ENABLED

#define POSITION_FLASHFLAG      0
#define POSITION_PROGRAMSIZE    1

#include "mbed.h"

/*
 * FUNCTION PROTOTYPES
 */
typedef  void (*pFunction)(void);
void Jump(void);

/*
 * CONSTRUCTORS
 */
#ifdef DEBUG_ENABLED
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

int main() {

    #ifdef DEBUG_ENABLED
    pc.baud(115200);
    pc.printf("Jumping to addr 0x%08X\n", APPLICATION_ADDRESS);
    pc.printf("**********************************************\n");
    #endif

    wait_ms(1000);

    Jump();

    while(1);

}

void Jump(void){
    pFunction JumpToApplication;
    uint32_t JumpAddress;

    // Jump to user application
    JumpAddress = *(__IO uint32_t*) (APPLICATION_ADDRESS + 4);
    JumpToApplication = (pFunction) JumpAddress;

    // Initialize user application's Stack Pointer
    __set_MSP(*(__IO uint32_t*) APPLICATION_ADDRESS);

    JumpToApplication();
}
