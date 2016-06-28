#include "mbed.h"
#include "rtos.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

PwmOut ledPwm(X02);

InterruptIn userButton(USER_BUTTON);

void sec_thread(void const *args) {
    while (true) {
        ledRed = !ledRed;
        pc.printf("sec_thread\n");
        Thread::wait(1000);
    }
}

void third_thread(void const *args) {
    while (true) {
        ledGrn = !ledGrn;
        pc.printf("third_thread\n");
        Thread::wait(2000);
    }
}

int speed = 6;

void threadLedPwm(void const *args) {
    ledPwm.period(0.005f);
    while(true) {
        for(float p = 0.0f; p < 1.0f; p += 0.05f) {
            ledPwm = p;
            Thread::wait(speed*10);
        }
        for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
            ledPwm = p;
            Thread::wait(speed*10);
        }
    }
}

void click() {
    pc.printf("click\n");
    speed -= 2;
    if (speed == 0) speed = 6;
}

int main() {
    pc.baud(115200);
    Thread thread1(sec_thread);
    Thread thread2(third_thread);
    Thread thread3(threadLedPwm);

    userButton.rise(&click);
    
    while (true) {
        ledSys = !ledSys;
        pc.printf("main\n");
        Thread::wait(500);
    }
}
