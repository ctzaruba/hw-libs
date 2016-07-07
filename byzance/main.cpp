#include "mbed.h"
#include "rtos.h"

/*
#include <Timer.h>

#include "ProtocolTimeout.h"
#include "CommunicationInterface.h"
#include "SerialPckt.h"
#include "WirelessPckt.h"
#include "Protocol.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"
*/

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

// Debug is slow :)
/*
#define MQTT_DEBUG 1
#define BYZANCE_DEBUG pc.printf
*/

DigitalOut	ledRed(LED_RED);
DigitalOut	ledGrn(LED_GREEN);

#include "byzance.h"
#include "build_datetime.h"

DigitalIn button(USER_BUTTON);

BYZANCE_DIGITAL_IN (led_red, {
    ledRed = value;
    pc.printf("DIN1: %d \n", value);
})


BYZANCE_DIGITAL_IN(led_green, {
    ledGrn = value;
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

    pc.printf("Firmware build datetime is %02d. %02d. %04d - %02d:%02d:%02d\n", BUILD_DAY, BUILD_MONTH, BUILD_YEAR_LEN4, BUILD_HOUR, BUILD_MINUTE, BUILD_SECOND);
    pc.printf("Waiting for connection...\n");

    HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

    //uint32_t i = 0;

    // pokud se byzance knihovně nepodaří připojit k serveru (vrátí nenulové číslo),
    // tak se resetne procesor a zkusí to znovu
	if(Byzance::connect()) NVIC_SystemReset();
	pc.printf("Succesfully connected to MQTT broker\n");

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
        Thread::wait(2);
    }
}
