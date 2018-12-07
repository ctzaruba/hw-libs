#include "byzance.h"
#include "RGB_matrix.h"


#define  PIN_R1   X00
#define  PIN_G1   X01
#define  PIN_B1   X02
#define  PIN_R2   X03
#define  PIN_G2   X04
#define  PIN_B2   X05
#define  PIN_A    X06
#define  PIN_B    X07
#define  PIN_C    X08
#define  PIN_D    X09
#define  PIN_CLK  X10
#define  PIN_LAT  X11
#define  PIN_OE   X12
#define  NUMBER_OF_DISPLAYS	2  // Insert number of displays connected in serial

// Init RGB matrix display class
RGB_matrix rgb(NUMBER_OF_DISPLAYS,PIN_R1,PIN_R2,PIN_G1,PIN_G2,PIN_B1,PIN_B2,PIN_CLK,PIN_LAT,PIN_OE,PIN_A,PIN_B,PIN_C,PIN_D);


void bin_busy(bool busy);


void init(){


    /* Is very handy to attach this callback to RGB_Matrix ticker, when you need to
    update program from cloud. Inner ticker of the RGB_Matrix class could block the update process at the background
    */
    Byzance::attach_bin_busy(&bin_busy);

    // Change color of cursor
    rgb.set_color(RGB_MATRIX_COLOR::RED);
    rgb.set_background(RGB_MATRIX_COLOR::NONE);
}

void loop(){


	rgb.set_color(RGB_MATRIX_COLOR::YELLOW);

    char *str = "Hello world";

    // Write "Hello world" on the first line
    rgb.put_line(str, 1);


	rgb.set_color(RGB_MATRIX_COLOR::RED);
    char *str2 = "doing good?";
    rgb.put_line(str2, 3);



    // ** In case you use 2 displays, you can use following code too **

    if(NUMBER_OF_DISPLAYS > 1){

    	// Change cursor color
    	rgb.set_color(RGB_MATRIX_COLOR::BLUE);
    	rgb.set_background(RGB_MATRIX_COLOR::RED);

    	// Put some chars
    	rgb.put_char(70,20,'!');
    	rgb.put_char(85,10,'*');
    	rgb.put_char(96,16,'&');

    	rgb.set_background(RGB_MATRIX_COLOR::NONE);
    	rgb.put_char(100,2,'%');
    	rgb.put_char(75,10,'#');

    }
    ThisThread::sleep_for(300);
}


void bin_busy(bool busy){
    if(busy){
    	rgb.detach_ticker();
    }else {
    	rgb.attach_ticker();
    }
}

