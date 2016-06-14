#include "mbed.h"
#include "WS2812.h"

WS2812 ws(PA_3, 10, 10, 60, 60, 10);

int HsvToRgb(unsigned char h, unsigned char s, unsigned char v) {
    unsigned char r, g, b;
    unsigned char region, remainder, p, q, t;

    if (s == 0)
    {
        r = v;
        g = v;
        b = v;
        return 0;
    }

    region = h / 43;
    remainder = (h - (region * 43)) * 6; 

    p = (v * (255 - s)) >> 8;
    q = (v * (255 - ((s * remainder) >> 8))) >> 8;
    t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

    switch (region)
    {
        case 0:
            r = v; g = t; b = p;
            break;
        case 1:
            r = q; g = v; b = p;
            break;
        case 2:
            r = p; g = v; b = t;
            break;
        case 3:
            r = p; g = q; b = v;
            break;
        case 4:
            r = t; g = p; b = v;
            break;
        default:
            r = v; g = p; b = q;
            break;
    }

    int out = 0;
    out |= r << 16;
    out |= g << 8;
    out |= b;

    return out;
}
 
int main()
{

    ws.useII(WS2812::GLOBAL);
    
    ws.setII(0x7F);

    unsigned char offset = 0;

    int colorbuf[10] = {};

    float miniOffset = 255.0f/10.0f;

    while(true) {

        for (int i = 0; i < 10; i++) {
            int o = offset + (i*miniOffset);
            colorbuf[i] = HsvToRgb((unsigned char)(o % 255), 255, 255);
        }

        ws.write(colorbuf);
        offset++;
        wait(0.01f);
    }

}
 