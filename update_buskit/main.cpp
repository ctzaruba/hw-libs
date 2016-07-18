#include "main.h"
#include "ProtocolDefinitions.h"
#include "CommunicationInterface.h"


DigitalOut 		red(LED_RED);		//  F411RE - LED2 green = PA_5
DigitalOut 		green(LED_GREEN);
DigitalOut 		sys(LED_SYS);
InterruptIn 	button(USER_BUTTON);

uint8_t 		pucTxt[50], pucData[700];
uint16_t 		i = 0;

Serial 			BusDbg(SERIAL_TX, SERIAL_RX);











#ifdef dfgdsfg
void prvGetRegistersFromStack( uint32_t *pulFaultStackAddress ){
/* These are volatile to try and prevent the compiler/linker optimising them
away as the variables never actually get used.  If the debugger won't show the
values of the variables, make them global my moving their declaration outside
of this function. */
volatile uint32_t r0;
volatile uint32_t r1;
volatile uint32_t r2;
volatile uint32_t r3;
volatile uint32_t r12;
volatile uint32_t lr; /* Link register. */
volatile uint32_t pc; /* Program counter. */
volatile uint32_t psr;/* Program status register. */

    r0 = pulFaultStackAddress[ 0 ];
    r1 = pulFaultStackAddress[ 1 ];
    r2 = pulFaultStackAddress[ 2 ];
    r3 = pulFaultStackAddress[ 3 ];

    r12 = pulFaultStackAddress[ 4 ];
    lr = pulFaultStackAddress[ 5 ];
    pc = pulFaultStackAddress[ 6 ];
    psr = pulFaultStackAddress[ 7 ];

    /* When the following line is hit, the variables contain the register values. */
   while(1){
	   sys = !sys;
	   wait_ms(40);
   }
}


/* The prototype shows it is a naked function - in effect this is just an
assembly function. */
static void HardFault_Handler( void ) __attribute__( ( naked ) );

/* The fault handler implementation calls a function called
prvGetRegistersFromStack(). */
static void HardFault_Handler(void)
{
    __asm volatile
    (
        " tst lr, #4                                                \n"
        " ite eq                                                    \n"
        " mrseq r0, msp                                             \n"
        " mrsne r0, psp                                             \n"
        " ldr r1, [r0, #24]                                         \n"
        " ldr r2, handler2_address_const                            \n"
        " bx r2                                                     \n"
        " handler2_address_const: .word prvGetRegistersFromStack    \n"
    );
}
#endif



/**
   * @brief Reports the name of the source file and the source line number
   * where the assert_param error has occurred.
   * @param file: pointer to the source file name
   * @param line: assert_param error line source number
   * @retval None
   */
void assert_failed(uint8_t* file, uint32_t line){
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
    ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */

	 while(1){
		   sys = !sys;
		   red = !red;
		   wait_ms(60);
	   }

}


extern "C" void HardFault_Handler() {

	//register unsigned int *pc __asm("r15");
	/*register unsigned int xpsr __asm("xpsr");
	register unsigned int iapsr __asm("iapsr");
	register unsigned int iepsr __asm("iepsr");
	register unsigned int ipsr __asm("ipsr");

	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> Hard Fault!\npc=0x%X, pc=0x%X, pc=0x%X, pc=0x%X, pc=0x%X\n",*pc);	//, xpsr, iapsr, iepsr, ipsr);*/

	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> Hard Fault!\n");

   while(1){
	   sys = !sys;
	   wait_ms(40);
   }

    //NVIC_SystemReset();
}
extern "C" void NMI_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> NMI Fault!\n");
    //NVIC_SystemReset();
}
extern "C" void MemManage_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> MemManage Fault!\n");
    //NVIC_SystemReset();
}
extern "C" void BusFault_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> BusFault Fault!\n");
    //NVIC_SystemReset();
}
extern "C" void UsageFault_Handler() {
	BusDbg.printf(">>>>>>>>>>>>>>>>>>>>>>>> UsageFault Fault!\n");
    //NVIC_SystemReset();
}







/* Vygeneruje testovaci data
* @param pucData
* @param ucLength - pocet dat v bytech
*/
void CreateDummyData(uint8_t* pucData, uint16_t uiLen) {
	for (uint16_t j = 0; j < uiLen; j++) {
		pucData[j] = (uint8_t) ('A') + j % 26;
	}
}

/*
Chip ID: 0x001C00054247430D20363439(1654224715), 163ms <LF><CR>
Chip ID: 0x001300244247430E20363439(1653634923)<LF><CR>, 26ms
Chip ID: 0x001C00064247430D20363439(1654224716)<LF><CR>, 473ms
Cekal jsem 484ms a odeslal svoje full ID (001C00064247430D20363439)<LF><CR>
Cekal jsem 484ms a odeslal svoje full ID (001300244247430E20363439)<LF><CR>
Cekal jsem 484ms a odeslal svoje full ID (001C00054247430D20363439)<LF><CR>
*/


void ButtonFun(void){
	uint32_t uiLen = 650;
	red = !red;
	wait_ms(250);

	BusDbg.printf((const char*)"Button pressed.\n\r");
    CreateDummyData(pucData, uiLen);

   	//Wrls.SendData(pucData, uiLen);
    Bus1.SendData(pucData, uiLen, SHORT_ID_YODA);
    //Bus1.DeviceExchangeID();
    //Bus2.SendBin(0, uiLen);
	BusDbg.printf((const char*)"Button exit.\n\r");
}




int main() {
	green = 1; 	red = 1; sys = 1; wait(0.2);
	green = 0; 	red = 0; sys = 0; wait(0.2);

	button.rise(&ButtonFun);
	BusDbg.baud(115200);
	GetChipID((char *)pucTxt);
	BusDbg.printf("BUS kit G2 - protokol test - %s,\n\rChip ID: 0x%s(seed %d)\n\r", __TIME__, pucTxt, GetChipSeed());


	InitCommunication();


	BusDbg.printf("------------\n\r");
	for(int i = 0; i < 5; i++){
		BusDbg.printf("%d: %3dms\n\r", i, (rand() % (64 + 4*i)) << 3);
	}
	BusDbg.printf("------------\n\r\n\r");

    while(1) {
    	//BusDbg.printf("%d\n\r", rand());
       	Thread::wait(200);
    	sys = !sys;
    }
}



#ifdef fdfd

#include "mbed.h"
//#include "USBSerial.h"

//Virtual serial port over USB
USBSerial serial;
DigitalOut red(LED1);		//  F411RE - LED2 green = PA_5
DigitalOut green(LED2);

int main(void) {
	red = 1;
	green = 1;

    while(1)    {
        serial.printf("I am a virtual serial port\r\n");
        green = !green;
        wait(0.5);
    }
}

#endif
