#include "byzance.h"

Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut conn_x00(X01);
DigitalOut conn_x01(X02);
DigitalOut conn_x02(X03);
DigitalOut conn_x03(X04);
DigitalOut conn_x04(X05);
DigitalOut conn_x05(X06);
DigitalOut conn_x06(X07);
DigitalOut conn_x07(X08);
DigitalOut conn_x08(X08);
DigitalOut conn_x09(X09);
DigitalOut conn_x10(X10);
DigitalOut conn_x11(X11);
DigitalOut conn_x12(X12);
DigitalOut conn_x13(X13);
DigitalOut conn_x14(X14);
DigitalOut conn_x15(X15);


// Y00 and Y01 - SERIAL_TX, SERIAL_RX
DigitalOut conn_y02(Y02);
DigitalOut conn_y03(Y03);
DigitalOut conn_y04(Y04);
DigitalOut conn_y05(Y05);
DigitalOut conn_y06(Y06);
DigitalOut conn_y07(Y07);
DigitalOut conn_y08(Y08);
DigitalOut conn_y09(Y09);
DigitalOut conn_y10(Y10);
DigitalOut conn_y11(Y11);
DigitalOut conn_y12(Y12);

DigitalOut conn_y13(Y13);
DigitalOut conn_y14(Y14);
DigitalOut conn_y15(Y15);
DigitalOut conn_y16(Y16);
DigitalOut conn_y17(Y17);
DigitalOut conn_y18(Y18);
DigitalOut conn_y19(Y19);
DigitalOut conn_y20(Y20);
DigitalOut conn_y21(Y21);
DigitalOut conn_y22(Y22);
DigitalOut conn_y23(Y23);
DigitalOut conn_y24(Y24);
DigitalOut conn_y25(Y25);
DigitalOut conn_y26(Y26);

void init(){

	pc.baud(115200);

    pc.printf("Compiled on %02d. %02d. %04d - %02d:%02d:%02d\n", __BUILD_DAY__, __BUILD_MONTH__, __BUILD_YEAR_LEN4__, __BUILD_HOUR__, __BUILD_MINUTE__, __BUILD_SECOND__);
    pc.printf("Version = %s%d.%d.%d;\n", (char*)BYZANCE_NAME, (unsigned int)BYZANCE_VERSION_MAJOR, (unsigned int)BYZANCE_VERSION_MINOR, (unsigned int)BYZANCE_VERSION_PATCH);
    pc.printf("Waiting for init...\n");
	pc.printf("ARM GCC NONEABI = %s.%s.%s\n", TOSTRING(__GNUC__), TOSTRING(__GNUC_MINOR__), TOSTRING(__GNUC_PATCHLEVEL__));

	pc.printf("*******************************\n");
	pc.printf("*       PINTEST YODAG3E        \n");
	pc.printf("*******************************\n");

}

void loop(){

	while(true){
		conn_x00 = 0;
		conn_x01 = 0;
		conn_x02 = 0;
		conn_x03 = 0;
		conn_x04 = 0;
		conn_x05 = 0;
		conn_x06 = 0;
		conn_x07 = 0;
		conn_x08 = 0;
		conn_x09 = 0;
		conn_x10 = 0;
		conn_x11 = 0;
		conn_x12 = 0;
		conn_x13 = 0;
		conn_x14 = 0;
		conn_x15 = 0;

		conn_y02 = 0;
		conn_y03 = 0;
		conn_y04 = 0;
		conn_y05 = 0;
		conn_y06 = 0;
		conn_y07 = 0;
		conn_y08 = 0;
		conn_y09 = 0;
		conn_y10 = 0;
		conn_y11 = 0;
		conn_y12 = 0;

		conn_y13 = 0;
		conn_y14 = 0;
		conn_y15 = 0;
		conn_y16 = 0;
		conn_y17 = 0;
		conn_y18 = 0;
		conn_y19 = 0;
		conn_y20 = 0;
		conn_y21 = 0;
		conn_y22 = 0;
		conn_y23 = 0;
		conn_y24 = 0;
		conn_y25 = 0;
		conn_y26 = 0;

		Thread::wait(1000);

		conn_x00 = 1;
		conn_x01 = 1;
		conn_x02 = 1;
		conn_x03 = 1;
		conn_x04 = 1;
		conn_x05 = 1;
		conn_x06 = 1;
		conn_x07 = 1;
		conn_x08 = 1;
		conn_x09 = 1;
		conn_x10 = 1;
		conn_x11 = 1;
		conn_x12 = 1;
		conn_x13 = 1;
		conn_x14 = 1;
		conn_x15 = 1;

		conn_y02 = 1;
		conn_y03 = 1;
		conn_y04 = 1;
		conn_y05 = 1;
		conn_y06 = 1;
		conn_y07 = 1;
		conn_y08 = 1;
		conn_y09 = 1;
		conn_y10 = 1;
		conn_y11 = 1;
		conn_y12 = 1;

		conn_y13 = 1;
		conn_y14 = 1;
		conn_y15 = 1;
		conn_y16 = 1;
		conn_y17 = 1;
		conn_y18 = 1;
		conn_y19 = 1;
		conn_y20 = 1;
		conn_y21 = 1;
		conn_y22 = 1;
		conn_y23 = 1;
		conn_y24 = 1;
		conn_y25 = 1;
		conn_y26 = 1;

		Thread::wait(1000);
		pc.printf("blink\n");
	}
}



