#include "mbed.h"
#include "rtos.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

// Debug is slow :)
//#define MQTT_DEBUG 1
//#define BYZANCE_DEBUG pc.printf

#include "byzance.h"

PwmOut ledSys(LED_SYS); //sys

DigitalOut led2(LED_RED); //red
DigitalOut led3(LED_GREEN); //green
//DigitalOut led4(LED4);

//PwmOut ledPwm1(PF_8);
//PwmOut ledPwm2(PE_14);

DigitalIn button(USER_BUTTON);
//AnalogIn ain0(PA_3);

uint8_t sysLedSpeed = 5;

void threadLedPwm(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    ledSys.period(0.005f);
    while(true) {
        for(float p = 0.0f; p < 1.0f; p += 0.05f) {
            ledSys = p;
            Thread::wait(sysLedSpeed*10);
        }
        for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
            ledSys = p;
            Thread::wait(sysLedSpeed*10);
        }
    }
}

BYZANCE_DIGITAL_IN (led_red, {
    led2 = value;
    pc.printf("DIN1: %d \n", value);
})


BYZANCE_DIGITAL_IN(led_green, {
    led3 = value;
    pc.printf("DIN2: %d \n", value);
})

BYZANCE_DIGITAL_IN(din555, {
    pc.printf("DIN555: %d \n", value);
})

BYZANCE_ANALOG_IN(pwmled1, {
    //ledPwm1 = value;
    pc.printf("AIN1: %f \n", value);
})

BYZANCE_ANALOG_IN(ain10, {
    pc.printf("AIN10: %f \n", value);
})


BYZANCE_MESSAGE_IN(test1, ByzanceString, ByzanceBool, ByzanceInt, {

    printf("test1\n");
    printf("arg1=%s\n", arg1);
    printf("arg2=%d\n", arg2);
    printf("arg3=%ld\n", arg3);

});

BYZANCE_MESSAGE_IN(test2, ByzanceFloat, ByzanceFloat, {

    printf("test2\n");
    printf("arg1=%f\n", arg1);
    printf("arg2=%f\n", arg2);

});

BYZANCE_MESSAGE_OUT(click1, ByzanceBool, ByzanceString, ByzanceFloat);

BYZANCE_MESSAGE_OUT(out3, ByzanceInt, ByzanceInt, ByzanceInt, ByzanceInt);

BYZANCE_MESSAGE_OUT(test666, ByzanceString, ByzanceString, ByzanceInt, ByzanceString, ByzanceString, ByzanceFloat, ByzanceBool, ByzanceString);

BYZANCE_DIGITAL_OUT(clicked1);
BYZANCE_ANALOG_OUT(analog1);

intptr_t freeMem()
{
    char   stackVariable;
    void   *heap;
    heap  = malloc(4);
    intptr_t size = (intptr_t)(void*)&stackVariable - (intptr_t)heap;
    free(heap);
    return size;
}


int main(int argc, char* argv[])
{
    pc.baud(115200);

    BYZANCE_UNUSED_ARG(argc);
    BYZANCE_UNUSED_ARG(argv);
    pc.printf("Start\n");

    HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

    Thread threadPwm(threadLedPwm);

    Byzance::connect("192.168.65.30", 1881);

    pc.printf("Connected (maybe)\n");

    sysLedSpeed = 1;

    bool lastButtonValue = false;

    char test[255];

    int clicked = 0;

    while(true) {
        if (button != lastButtonValue) {
            lastButtonValue = button;

            pc.printf("CLICK: %d \n", lastButtonValue);

            snprintf(test, sizeof(test), "Click #%d", clicked);

            click1(lastButtonValue, test, 0.6f);

            clicked1(lastButtonValue);

            if (lastButtonValue) {

                //HAL_NVIC_SystemReset();


                analog1(66.55f);

                out3(11, 22, 33, 44);
            } else {
                clicked++;

                test666("Frantisek", "Dobrota", 666, "rodak", "z blizke", 12346.789, true, "vesnice");
            }

            pc.printf("freeMem: %d \n", freeMem());
        }
        Thread::wait(1);
    }
}
