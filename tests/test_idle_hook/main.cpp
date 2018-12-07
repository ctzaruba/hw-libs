#include "mbed.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

volatile uint32_t idle_counter = 0;

Ticker idle_overview;

void idle_hook(){
	idle_counter++;
}

void show_idle_counter(){
	pc.printf("Idle hook = %u\n", idle_counter);
	idle_counter = 0;
}

/*
 * Pokud procesor není vytížený, motáme se u Yody okolo čísla
 * 11153959 (někdy dvojnásobek); tj při 168 MHz cca 66392 tiků za MHz
 * Device
 *  1758912 (někdy dvojnásobek); tj při 48 MHz cca 36644 tiků za MHz
 */

int main(int argc, char* argv[]){

	uint32_t j = 0;

	// idle hook
	Thread::attach_idle_hook(&idle_hook);

	// idle monitoring
	idle_overview.attach(&show_idle_counter, 1.0);

	pc.baud(115200);

	pc.printf("Idle hook measure start\n");

    // Main loop
	while(true){

		// osWaitForever - vklákno spí a CPU se 100% času fláká
		// nějaké číslo - procesor chvilku spí a chvilku něco hloupého počítá
		ThisThread::sleep_for(osWaitForever);
		for(uint32_t i = 0; i<1000000; i++){
			j=i%2;
		}
    }
}

