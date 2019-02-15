#include "mbed.h"
#include "OledDisplaySSD1322.h"

unsigned char fontTerminal_5x8[] = {
0x00, 0x00, 0x00, 0x00, 0x00,   //Char
0x00, 0x02, 0x5e, 0x02, 0x00,   //Char !
0x07, 0x03, 0x00, 0x07, 0x03,   //Char "
0x24, 0x7e, 0x24, 0x7e, 0x24,   //Char #
0x41, 0x49, 0x51, 0x49, 0x45,   //Char $    // Zatrzitko zaskrtle
0x63, 0x13, 0x08, 0x64, 0x62,   //Char %
0x41, 0x41, 0x41, 0x41, 0x41,    //Char &    // Zatrzitko prazdne
0x00, 0x00, 0x03, 0x03, 0x00,   //Char '    // Predelano na znak stupnu �
0x00, 0x3e, 0x41, 0x00, 0x00,   //Char (
0x00, 0x41, 0x3e, 0x00, 0x00,   //Char )
0x08, 0x3e, 0x1c, 0x3e, 0x08,   //Char *
0x08, 0x08, 0x3e, 0x08, 0x08,   //Char +
0x00, 0xe0, 0x60, 0x00, 0x00,   //Char ,
0x08, 0x08, 0x08, 0x08, 0x08,   //Char -
0x00, 0x60, 0x60, 0x00, 0x00,   //Char .
0x20, 0x10, 0x08, 0x04, 0x02,   //Char /
0x3e, 0x51, 0x49, 0x45, 0x3e,   //Char 0
0x00, 0x42, 0x7f, 0x40, 0x00,   //Char 1
0x62, 0x51, 0x49, 0x49, 0x46,   //Char 2
0x22, 0x49, 0x49, 0x49, 0x36,   //Char 3
0x18, 0x14, 0x12, 0x7f, 0x10,   //Char 4
0x2f, 0x49, 0x49, 0x49, 0x31,   //Char 5
0x3c, 0x4a, 0x49, 0x49, 0x30,   //Char 6
0x01, 0x71, 0x09, 0x05, 0x03,   //Char 7
0x36, 0x49, 0x49, 0x49, 0x36,   //Char 8
0x06, 0x49, 0x49, 0x29, 0x1e,   //Char 9
0x00, 0x6c, 0x6c, 0x00, 0x00,   //Char :
0x00, 0xec, 0x6c, 0x00, 0x00,   //Char ;
0x08, 0x14, 0x22, 0x41, 0x00,   //Char <
0x24, 0x24, 0x24, 0x24, 0x24,   //Char =
0x00, 0x41, 0x22, 0x14, 0x08,   //Char >
0x02, 0x01, 0x59, 0x09, 0x06,   //Char ?
0x3e, 0x41, 0x5d, 0x55, 0x1e,   //Char @
0x7e, 0x11, 0x11, 0x11, 0x7e,   //Char A
0x7f, 0x49, 0x49, 0x49, 0x36,   //Char B
0x3e, 0x41, 0x41, 0x41, 0x22,   //Char C
0x7f, 0x41, 0x41, 0x41, 0x3e,   //Char D
0x7f, 0x49, 0x49, 0x49, 0x41,   //Char E
0x7f, 0x09, 0x09, 0x09, 0x01,   //Char F
0x3e, 0x41, 0x49, 0x49, 0x7a,   //Char G
0x7f, 0x08, 0x08, 0x08, 0x7f,   //Char H
0x00, 0x41, 0x7f, 0x41, 0x00,   //Char I
0x30, 0x40, 0x40, 0x40, 0x3f,   //Char J
0x7f, 0x08, 0x14, 0x22, 0x41,   //Char K
0x7f, 0x40, 0x40, 0x40, 0x40,   //Char L
0x7f, 0x02, 0x04, 0x02, 0x7f,   //Char M
0x7f, 0x02, 0x04, 0x08, 0x7f,   //Char N
0x3e, 0x41, 0x41, 0x41, 0x3e,   //Char O
0x7f, 0x09, 0x09, 0x09, 0x06,   //Char P
0x3e, 0x41, 0x51, 0x21, 0x5e,   //Char Q
0x7f, 0x09, 0x09, 0x19, 0x66,   //Char R
0x26, 0x49, 0x49, 0x49, 0x32,   //Char S
0x01, 0x01, 0x7f, 0x01, 0x01,   //Char T
0x3f, 0x40, 0x40, 0x40, 0x3f,   //Char U
0x1f, 0x20, 0x40, 0x20, 0x1f,   //Char V
0x3f, 0x40, 0x3c, 0x40, 0x3f,   //Char W
0x63, 0x14, 0x08, 0x14, 0x63,   //Char X
0x07, 0x08, 0x70, 0x08, 0x07,   //Char Y
0x71, 0x49, 0x45, 0x43, 0x00,   //Char Z
0x00, 0x7f, 0x41, 0x41, 0x00,   //Char [
0x02, 0x04, 0x08, 0x10, 0x20,   //Char Zpetne lomitko - NESMI zde byt ten znak -> chyba pri kresleni
0x00, 0x41, 0x41, 0x7f, 0x00,   //Char ]
0x04, 0x02, 0x01, 0x02, 0x04,   //Char ^
0x80, 0x80, 0x80, 0x80, 0x80,   //Char _
0x00, 0x03, 0x07, 0x00, 0x00,   //Char `
0x20, 0x54, 0x54, 0x54, 0x78,   //Char a
0x7f, 0x44, 0x44, 0x44, 0x38,   //Char b
0x38, 0x44, 0x44, 0x44, 0x28,   //Char c
0x38, 0x44, 0x44, 0x44, 0x7f,   //Char d
0x38, 0x54, 0x54, 0x54, 0x08,   //Char e
0x08, 0x7e, 0x09, 0x09, 0x00,   //Char f
0x18, 0xa4, 0xa4, 0xa4, 0x7c,   //Char g
0x7f, 0x04, 0x04, 0x78, 0x00,   //Char h
0x00, 0x00, 0x7d, 0x40, 0x00,   //Char i
0x40, 0x80, 0x84, 0x7d, 0x00,   //Char j
0x7f, 0x10, 0x28, 0x44, 0x00,   //Char k
0x00, 0x00, 0x7f, 0x40, 0x00,   //Char l
0x7c, 0x04, 0x18, 0x04, 0x78,   //Char m
0x7c, 0x04, 0x04, 0x78, 0x00,   //Char n
0x38, 0x44, 0x44, 0x44, 0x38,   //Char o
0xfc, 0x44, 0x44, 0x44, 0x38,   //Char p
0x38, 0x44, 0x44, 0x44, 0xfc,   //Char q
0x44, 0x78, 0x44, 0x04, 0x08,   //Char r
0x08, 0x54, 0x54, 0x54, 0x20,   //Char s
0x04, 0x3e, 0x44, 0x24, 0x00,   //Char t
0x3c, 0x40, 0x20, 0x7c, 0x00,   //Char u
0x1c, 0x20, 0x40, 0x20, 0x1c,   //Char v
0x3c, 0x60, 0x30, 0x60, 0x3c,   //Char w
0x00, 0x6c, 0x10, 0x10, 0x6c,   //Char x
0x00, 0x9c, 0xa0, 0x60, 0x3c,   //Char y
0x00, 0x64, 0x54, 0x54, 0x4c,   //Char z
0x00, 0xc0, 0xb0, 0x8c, 0xa3,   //Char {    TROJUHELNIk ERROR
0x00, 0x00, 0x7F, 0x00, 0x00,   //Char |
0xa3, 0x8c, 0xb0, 0xc0, 0x00,   //Char }    TROJUHELNIk ERROR
0x18, 0x18, 0x7E, 0x3C, 0x18   //Char ~     HEZKA SIPKA ->
};

/**--------------------------------------------------------------------
  Function Name:    setRemap
  Description:   	 selects the direction in which pixels are writen on the ram
  Inputs:       	x - 1 Vertical or 0 Horizontal
  Returns:        void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::setRemapDirection(uint8_t x){
	int8_t cmd;
	if (x==0) cmd = 0x16;
	else 			cmd = 0x17;

	sendCommand(0xA0); //set re-map
  sendData(cmd);
  sendData(0x11);

}
/**--------------------------------------------------------------------
  Function Name:    setEnabled
  Description:   	 enables or disables the display
  Inputs:       	x - 1 disabled or 0 enabled
  Returns:        void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::setEnabled(uint8_t x){
	if (x==0) cs = 0;
	else 			cs = 1;

}
/**--------------------------------------------------------------------
  Function Name:    spiWrite
  Description:			sends data trough spi connection
  Inputs:       		c - 8bytes data
  Returns:          void
----------------------------------------------------------------------**/
inline void OledDisplaySSD1322::spiWrite(uint8_t c){
	cs = 0;
	spi.write(c);
	cs = 1;
}
/**--------------------------------------------------------------------
  Function Name:    sendCommand
  Description:			sets command mode and send the instruction
  Inputs:       		c - command code
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::sendCommand(uint8_t c) {

	a0 = 0;
	spiWrite(c);

}
/**--------------------------------------------------------------------
  Function Name:    sendData
  Description:		sets data mode and sends the instruction
  Inputs:       	c -  data
  Returns:        void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::sendData(uint8_t c) {

	a0 = 1;
	spiWrite(c);

}

/**--------------------------------------------------------------------
  Function Name:    writeRAM
  Description:			sends the command for writting in ram memory
  Inputs:       	  void
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::writeRAM(void){

	sendCommand(0x5C);

}

/**--------------------------------------------------------------------
  Function Name:    setColumn
  Description:   		sets the starting and ending column for remaping pixels
  Inputs:       	 a - starting column b- ending colummn  (0-127)
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::setColumn(unsigned char a, unsigned char b) {
	if(a>127) a = 127; //boundary check (MIN xPos = 0, MAX xPos = 127)
	if(b>127) b = 127; //boundary check (MIN xPos = 0, MAX xPos = 127)
 	a = a/2; //account for GDDRAM address mapping
	b = b/2; //account for GDDRAM address mapping
  a+=28; //account for GDDRAM address mapping
	b+=28; //account for GDDRAM address mapping

		sendCommand(0x15); //set column (x-axis) start/end address
 		sendData(a); //column start; 28 is left-most column
 		sendData(b); //column end; 91 is right-most column

}

/**--------------------------------------------------------------------
  Function Name:    setRow
  Description:   	sets initial and ending row to write in ram memory
  Inputs:       	a - starting row, b - ending row (0-63)
  Returns:          -
----------------------------------------------------------------------**/
void OledDisplaySSD1322::setRow(unsigned char a, unsigned char b) {
	if(a>63) a = 63; //boundary check (MIN yPos = 0, MAX yPos = 63)
	if(b>63) b = 63; //boundary check (MIN yPos = 0, MAX yPos = 63)

    sendCommand(0x75); //set row (y-axis) start/end address
    sendData(a); //   Default => 0x00, row start; 0 is top row
    sendData(b); //   Default => 0x4F, row end; 63 is bottom row

}

/**--------------------------------------------------------------------
  Function Name:    setPixel
  Description:   	sets the value of two pixels
  Inputs:       	x - xpos, y - y pos, color1 - color of first pixel, color2- color of second pixel (0-255)
  Returns:         void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::setPixel(uint8_t x, uint8_t y, uint8_t color1, uint8_t color2) {
  if ((x >= LCDWIDTH) || (y >= LCDHEIGHT))
    return;


	 setColumn(x,x); //set column (x-axis) start/end address
	 setRow(y,y); //set row (y-axis) start/end address
	 writeRAM(); //single byte command (0x5C) to initiate pixel data write to GDDRAM;
	 sendData(color1); //write 1st of 2 pixels to the display
	 sendData(color2); //write 2nd of 2 pixels to the display

}

/**--------------------------------------------------------------------
  Function Name:    drawString
  Description:   		draws a string in vertical mode
  Inputs:       		x - x coordinate ,  y - y coordinate , c - string, size - text size 1 or 2, color - color of text (0-255)
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::drawString(uint8_t x, uint8_t y, const char *c, uint8_t size, uint8_t color) {

	while (c[0] != 0) {

		drawChar(x, y, c[0], size, color);
		c++;

		if (verticalMode==1) y += 6;	// 6 pixels wide  break;
		else x += 6;

		if (x >= LCDWIDTH){
			return;
		}

		if (y >= LCDHEIGHT)
			return;        			// ran out of space
		}
}
/**--------------------------------------------------------------------
  Function Name:   drawChar
  Description:   	draws a character in the screen in vertical mode
  Inputs:       	x - x coordinate, - y - y coordinate, size - char size 1 or 2 , color - color of char (0-255)
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::drawChar(uint8_t x,uint8_t y, char c, uint8_t size, uint8_t color){

	unsigned char line1;
	unsigned char line2;
	int pixel1;
	int pixel2;
	int charW=5;
	int charH;

	switch(size){
	case 1: charH=8;  break;
	case 2: charH=16;  break;
	default: charH=8;

  }

	unsigned char charData[6*8] ;//6x8 in case of horizontal mode
	if (x%2 !=0){x++;} // it is not possible to start from an odd column

 if (verticalMode==1) {

	 for(int i = 0; i < 5; i++){

 		line1 = fontTerminal_5x8[((c-32)*5)+i];
 			for(int j = 0; j < 8/2; j++){
 				pixel1 = (line1 & (1<<j*2)) >> j*2;
 				pixel2 = (line1 & (1<<j*2+1)) >> j*2+1;
 				charData[(8/2-i)*8+2*j]=pixel1*color;
 				charData[(8/2-i)*8+2*j+1]=pixel2*color;

 			}
 		}
		setColumn(x,x+charH-1); //set column (x-axis) start/end address
		setRow(y,y+charW-1); //set row (y-axis) start/end address

 } else {

	 for(int i = 0; i < 5; i+=2){
		 line1 = fontTerminal_5x8[((c-32)*5)+i];
		 if (i==4) {line2 = 0x00;}
		 else line2 = fontTerminal_5x8[((c-32)*5)+i+1];

			for(int j = 0; j < 8; j++){
				pixel1 = (line1 & (1<<j)) >> j;
				pixel2 = (line2 & (1<<j)) >> j;
				charData[j*2+i/2*16]=pixel1*color;
				charData[j*2+i/2*16+1]=pixel2*color;

			}
		}
		setColumn(x,x+charW-1); //set column (x-axis) start/end address
		setRow(y,y+charH-1); //set row (y-axis) start/end address
 }


		writeRAM(); //single byte command (0x5C) to initiate pixel data write to GDDRAM

		switch(size){
			case 1:
				if (verticalMode==1) {
					for(int i = 39; i >= 0; i--){
						sendData(charData[i]);
					}
				}
				else{
					for(int i = 0 ; i < 6*8; i++){
						sendData(charData[i]);
					}
				}
				break;

		case 2:
			if (verticalMode==1) {
				for(int i = 39; i >= 0; i--){
					sendData(charData[i]);
					sendData(charData[i]);
				}
			}
			else{
				for(int i = 0 ; i < 6*8; i+=2){
					sendData(charData[i]);
					sendData(charData[i+1]);
					sendData(charData[i]);
					sendData(charData[i+1]);
				}
			}
		break;

		default: break;
		}




}

/**--------------------------------------------------------------------
  Function Name:    drawLine
  Description:   	draws a line on the display
  Inputs:       	x0, y0 - starting point , x1,y1 - ending point, color - color (0-255)
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::drawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color) {

	uint8_t steep = abs(y1 - y0) > abs(x1 - x0);
	if (steep) {
		swap(x0, y0);
		swap(x1, y1);
	}

	if (x0 > x1) {
		swap(x0, x1);
		swap(y0, y1);
	}

  uint8_t dx, dy;
  dx = x1 - x0;
  dy = abs(y1 - y0);

  int8_t err = dx / 2;
  int8_t ystep;

  if (y0 < y1) {
    ystep = 1;
  } else {
    ystep = -1;}

  for (; x0<=x1; x0++) {
    if (steep) {
      setPixel(y0, x0, color, color);
    } else {
      setPixel(x0, y0, color, color);
    }
    err -= dy;
    if (err < 0) {
      y0 += ystep;
      err += dx;
    }
  }
}

/**--------------------------------------------------------------------
  Function Name:    drawRect
  Description:   	draws a rectangle on the display
  Inputs:       	x,y - starting point, w - width, h - height, color1 - color of first pixel , color2 -  color of second pixel
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::drawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color1, uint8_t color2 ) {

	if (w<1 || h<1) return;

	unsigned int i;
	 setColumn(x,x+w-1); //set column (x-axis) start/end address
	 setRow(y,y+h-1); //set row (y-axis) start/end address
	 writeRAM(); //single byte command (0x5C) to initiate pixel data write to GDDRAM;
	 for(i=0;i<w*h;i++){
	 sendData(color1);
	 sendData(color2);
	 }
}

/**--------------------------------------------------------------------
  Function Name:    drawCircle
  Description:   	draws a circle on the display
  Inputs:       	x0,y0 - center , r - radius, color - color (0-255)
  Returns:        void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::drawCircle(uint8_t x0, uint8_t y0, uint8_t r,
			uint8_t color) {

  int8_t f = 1 - r;
  int8_t ddF_x = 1;
  int8_t ddF_y = -2 * r;
  int8_t x = 0;
  int8_t y = r;

  setPixel(x0, y0+r,color,color);
  setPixel(x0, y0-r,color,color);
  setPixel(x0+r, y0,color,color);
  setPixel(x0-r, y0,color,color);

  while (x<y) {
    if (f >= 0) {
      y--;
      ddF_y += 2;
      f += ddF_y;
    }
    x++;
    ddF_x += 2;
    f += ddF_x;

    setPixel(x0 + x, y0 + y,color,color);
    setPixel(x0 - x, y0 + y,color,color);
    setPixel(x0 + x, y0 - y,color,color);
    setPixel(x0 - x, y0 - y,color,color);

    setPixel(x0 + y, y0 + x,color,color);
    setPixel(x0 - y, y0 + x,color,color);
    setPixel(x0 + y, y0 - x,color,color);
    setPixel(x0 - y, y0 - x,color,color);

  }

}

/**--------------------------------------------------------------------
  Function Name:    setVerticalMode
  Description:   		allows the display to draw either in vertical or horizontal
  Inputs:       	x - true (vertical), false (horizontal)
  Returns:         vpoid
----------------------------------------------------------------------**/
void OledDisplaySSD1322::setVerticalMode(bool x){
	if (x==true) {
		verticalMode=1;
		setRemapDirection(REMAPING_HORIZONTAL);
	}else{
		verticalMode=0;
		setRemapDirection(REMAPING_VERTICAL);
	}


}

/**--------------------------------------------------------------------
  Function Name:    init
  Description:   	sends the requred initial commands to set the display correctly horizontal remapping is used
  Inputs:       	void
  Returns:         vpoid
----------------------------------------------------------------------**/
void OledDisplaySSD1322::init(void) {
 if (cs > 0) cs = 0; // CS low so it'll listen to us
 rst = 0; wait_ms(5); rst = 1; wait_ms(5);// toggle RST low to reset;
 verticalMode=1;
 sendCommand(0xAE); //display OFF
 sendCommand(0xB3); //set CLK div. & OSC freq.
 sendData(0x91);
 sendCommand(0xCA); //set MUX ratio
 sendData(0x3F);
 sendCommand(0xA2); //set offset
 sendData(0x00);
 sendCommand(0xAB); //function selection
 sendData(0x01);
 sendCommand(0xA0); //set re-map
 sendData(0x16); //0x16 horizontal 0x17 vertical
 sendData(0x11);
 sendCommand(0xC7); //master contrast current
 sendData(0x0F);
 sendCommand(0xC1); //set contrast current
 sendData(0x9F);
 sendCommand(0xB1); //set phase length
 sendData(0xF2);
 sendCommand(0xBB); //set pre-charge voltage
 sendData(0x1F);
 sendCommand(0xB4); //set VSL
 sendData(0xA0);
 sendData(0xFC);
 sendCommand(0xBE); //set VCOMH
 sendData(0x04);
 sendCommand(0xA6); //set display mode
 sendCommand(0xAF); //display ON
 clear();
 cs = 1;
}

/**--------------------------------------------------------------------
  Function Name:    clear
  Description:   	 clears the screen
  Inputs:       	 void
  Returns:          void
----------------------------------------------------------------------**/
void OledDisplaySSD1322::clear(void) {
	unsigned int i;
	 setColumn(0,127); //set column (x-axis) start/end address
	 setRow(0,63); //set row (y-axis) start/end address
	 writeRAM(); //single byte command (0x5C) to initiate pixel data write to GDDRAM;
	 for(i=0;i<4096;i++){ // ((91-28)+1)*((63-0)+1)
	 sendData(0x00);
	 sendData(0x00);
	 }
}
