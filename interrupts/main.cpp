#include "mbed.h"
 
Serial pc(D1, D0); // tx, rx
DigitalOut myled1(LED1);
DigitalOut myled2(D7);
DigitalOut myled3(D8);
DigitalOut myled4(A0);
InterruptIn button1(PA_4);
InterruptIn button2(PA_1);
Ticker ticker;


void btn1() {
	pc.printf("btn1\n");
    myled3 = 1;
    int i = 0;
    while (i < 10000000) {
    	i++;
    }
    myled3 = 0;
}
 
void btn2() {
	pc.printf("btn2\n");
    myled4 = !myled4;
}
 
void tick() {
    myled2 = !myled2;
}
 

int main() {

	ticker.attach(&tick, 0.1);

	button1.fall(&btn1);
	button2.fall(&btn2);

	button1.mode(PullUp);
	button2.mode(PullUp);

	NVIC_SetPriority(EXTI0_1_IRQn, 0);
	NVIC_SetPriority(EXTI4_15_IRQn, 1);

	myled2 = 0;
	myled3 = 0;
	myled4 = 0;

    pc.printf("Hello World!\n");
    while(1) {
        myled1 = 1;
        wait(0.2);
        myled1 = 0;
        wait(0.2);
        pc.printf("Test!\n");
    }
}
