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


void bin_busy(bool busy);

void init(){

    //Inicializece statické třídy displeje
    RGB_matrix::Init(PIN_R1,PIN_R2,PIN_G1 ,PIN_G2,PIN_B1,PIN_B2,PIN_CLK,PIN_LAT,PIN_OE,PIN_A,PIN_B,PIN_C,PIN_D);

    /* Is very handy to attach this callback to RGB_Matrix ticker, when you need to
    update program from cloud. Inner ticker of the RGB_Matrix class could block the update process at the background
    */
    Byzance::attach_bin_busy(&bin_busy);

    // Změní barvu kurzoru
    RGB_matrix::set_color(RGB_MATRIX_COLOR::RED);
    RGB_matrix::set_background(RGB_MATRIX_COLOR::NONE);
}

void loop(){

    // Change cursor color
    RGB_matrix::set_color(RGB_MATRIX_COLOR::YELLOW);

    char *str = "Hello world";

    // Write "Hello world" on the first line
    RGB_matrix::put_line(str, 1);

    // Change cursor color
    RGB_matrix::set_color(RGB_MATRIX_COLOR::BLUE);

    // Put char on the coordinates (50,20)
    RGB_matrix::put_char(50,20,'!');

    Thread::wait(300);
}


void bin_busy(bool busy){
    if(busy){
           RGB_matrix::detach_ticker();
    }else {
      RGB_matrix::attach_ticker();
    }
}
