#include "mbed.h"
#include "inc_blink.h"
#include "Ser/Ser.h"
 
Ser s;
Blink b;
 
int main() {
    s.write();
    b.start();
}
