#include "byzance_faults.h"

DigitalOut	ledError(LED_RED);

Serial serialFault(SERIAL_TX, SERIAL_RX);

/**
 * The CFSR indicates the cause of a MemManage fault, BusFault, or UsageFault.
 * http://infocenter.arm.com/help/index.jsp?topic=/com.arm.doc.dai0298a/DAFGGBJD.html
 */
extern "C" void HardFault_Handler() {
	serialFault.printf("\n");
	#if defined(TARGET_BYZANCE_YODAG2)
	serialFault.printf("hardfault: SCB->HFSR = 0x%08x\n", SCB->HFSR);
	serialFault.printf("hardfault: SCB->CFSR = 0x%08x\n", SCB->CFSR );
	serialFault.printf("hardfault: DWT->PCSR = 0x%08x\n", DWT->PCSR);
	#endif

	int *pc_reg asm ("r15");
	int *lr_reg asm ("r14");
	int *msp_reg asm ("r13");

	serialFault.printf("hardfault: R15 = 0x%08x \n", *pc_reg);
	serialFault.printf("hardfault: R14 = 0x%08x \n", *lr_reg);
	serialFault.printf("hardfault: R13 = 0x%08x \n", *msp_reg);

	#if BYZANCE_RESET_AFTER_FAILURE
		NVIC_SystemReset();
	#else
		while(1){
			ledError.write(1);
			wait_ms(80);
			ledError.write(0);
			wait_ms(80);
		}
	#endif
}

extern "C" void NMI_Handler() {

	serialFault.printf("\n");
	serialFault.printf("nmi fault\n");

#if BYZANCE_RESET_AFTER_FAILURE
	NVIC_SystemReset();
#else
	while(1){
		ledError.write(1);
		wait_ms(80);
		ledError.write(0);
		wait_ms(80);
	}
#endif
}

extern "C" void MemManage_Handler() {

	serialFault.printf("\n");
	serialFault.printf("mem manage fault\n");

#if BYZANCE_RESET_AFTER_FAILURE
	NVIC_SystemReset();
#else
	while(1){
		ledError.write(1);
		wait_ms(80);
		ledError.write(0);
		wait_ms(80);
	}
#endif
}

extern "C" void BusFault_Handler() {

	serialFault.printf("\n");
	serialFault.printf("bus fault\n");

#if BYZANCE_RESET_AFTER_FAILURE
	NVIC_SystemReset();
#else
	while(1){
		ledError.write(1);
		wait_ms(80);
		ledError.write(0);
		wait_ms(80);
	}
#endif
}

extern "C" void UsageFault_Handler() {

	serialFault.printf("\n");
	serialFault.printf("usage fault\n");

	#if BYZANCE_RESET_AFTER_FAILURE
		NVIC_SystemReset();
	#else
		while(1){
			ledError.write(1);
			wait_ms(80);
			ledError.write(0);
			wait_ms(80);
		}
	#endif
}
