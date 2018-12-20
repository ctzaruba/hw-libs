
#define swap(a, b) { uint8_t t = a; a = b; b = t; }

#define BLACK 0xFF
#define GREY 0x7F
#define WHITE 0x00

#define LCDWIDTH 128
#define LCDHEIGHT 64

#define FONT_SIZE_8 1
#define FONT_SIZE_16 2

#define REMAPING_HORIZONTAL 0
#define REMAPING_VERTICAL 1

class OledDisplaySSD1322 {
 public:
  OledDisplaySSD1322(PinName MOSI,PinName MISO ,PinName SCLK, PinName A0, PinName RST, PinName CS) : spi(MOSI,MISO,SCLK), a0(A0), rst(RST) , cs(CS) {}

  void init(void);
  void clear(void);

  void setVerticalMode(bool x);
  void setRemapDirection(uint8_t x);
  void setEnabled(uint8_t x);
  void sendCommand(uint8_t c);
  void sendData(uint8_t c);
  void writeRAM(void);
  void setColumn(unsigned char a, unsigned char b) ;
  void setRow(unsigned char a, unsigned char b) ;
  void setPixel(uint8_t x, uint8_t y, uint8_t color1, uint8_t color2);

  void drawCircle(uint8_t x0, uint8_t y0, uint8_t r,uint8_t color);
  void drawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h,uint8_t color1, uint8_t color2 );
  void drawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,uint8_t color);
  void drawChar(uint8_t x,uint8_t y,  char c, uint8_t size, uint8_t color);
  void drawString(uint8_t , uint8_t , const char *, uint8_t =1, uint8_t =255);


 private:
  SPI spi;
  DigitalOut cs;
  DigitalOut a0;
  DigitalOut rst;
  int8_t verticalMode;

  void spiWrite(uint8_t c);
};
