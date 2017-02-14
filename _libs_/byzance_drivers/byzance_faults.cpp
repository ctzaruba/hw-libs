#include "byzance_faults.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"

DigitalOut	ledError(LED_RED);

#define FAUL_DEBUG(...);			ByzanceLogger::log(__VA_ARGS__);



/**
 * The CFSR indicates the cause of a MemManage fault, BusFault, or UsageFault.
 * http://infocenter.arm.com/help/index.jsp?topic=/com.arm.doc.dai0298a/DAFGGBJD.html
 */
extern "C" void HardFault_Handler() {
	FAUL_DEBUG("\n");
	#if defined(TARGET_BYZANCE_YODAG2)
	FAUL_DEBUG("hardfault: SCB->HFSR = 0x%08x\n", SCB->HFSR);
	FAUL_DEBUG("hardfault: SCB->CFSR = 0x%08x\n", SCB->CFSR );
	FAUL_DEBUG("hardfault: DWT->PCSR = 0x%08x\n", DWT->PCSR);
	#endif

	int *pc_reg asm ("r15");
	int *lr_reg asm ("r14");
	int *msp_reg asm ("r13");

	FAUL_DEBUG("hardfault: R15 = 0x%08x \n", *pc_reg);
	FAUL_DEBUG("hardfault: R14 = 0x%08x \n", *lr_reg);
	FAUL_DEBUG("hardfault: R13 = 0x%08x \n", *msp_reg);

	#if BYZANCE_RESET_AFTER_FAILURE
		NVIC_SystemReset();
	#else
		while(1){
			FAUL_DEBUG("HardFault_Handler\n");

			ledError.write(1);
			wait_ms(80);
			ledError.write(0);
			wait_ms(80);
		}
	#endif
}

extern "C" void NMI_Handler() {

	FAUL_DEBUG("\n");
	FAUL_DEBUG("nmi fault\n");

#if BYZANCE_RESET_AFTER_FAILURE
	NVIC_SystemReset();
#else
	while(1){
		FAUL_DEBUG("NMI_Handler\n");
		ledError.write(1);
		wait_ms(80);
		ledError.write(0);
		wait_ms(80);
	}
#endif
}

extern "C" void MemManage_Handler() {

	FAUL_DEBUG("\n");
	FAUL_DEBUG("mem manage fault\n");

#if BYZANCE_RESET_AFTER_FAILURE
	NVIC_SystemReset();
#else
	while(1){
		FAUL_DEBUG("MemManage_Handler\n");
		ledError.write(1);
		wait_ms(80);
		ledError.write(0);
		wait_ms(80);
	}
#endif
}

extern "C" void BusFault_Handler() {

	FAUL_DEBUG("\n");
	FAUL_DEBUG("bus fault\n");

#if BYZANCE_RESET_AFTER_FAILURE
	NVIC_SystemReset();
#else
	while(1){
		FAUL_DEBUG("BusFault_Handler\n");
		ledError.write(1);
		wait_ms(80);
		ledError.write(0);
		wait_ms(80);
	}
#endif
}

extern "C" void UsageFault_Handler() {

	FAUL_DEBUG("\n");
	FAUL_DEBUG("usage fault\n");

	#if BYZANCE_RESET_AFTER_FAILURE
		NVIC_SystemReset();
	#else
		while(1){
			FAUL_DEBUG("UsageFault_Handler\n");
			ledError.write(1);
			wait_ms(80);
			ledError.write(0);
			wait_ms(80);
		}
	#endif
}
