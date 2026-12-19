#pragma once
Adafruit_ST7789 lcd(&SPI,TFT_CS,TFT_DC,TFT_RST);
int nextRow=240;
void beginPanel(){
 SPI.begin(TFT_SCLK,-1,TFT_MOSI,TFT_CS);
 // With CS permanently active, establish idle-high SCLK before the driver
 // pulses RES. Otherwise the first mode switch can clock an unwanted bit.
 SPI.setDataMode(SPI_MODE3);
 lcd.init(240,240,SPI_MODE3);
 lcd.setRotation(TFT_ROTATION);
 lcd.setSPISpeed(TFT_HZ);
 if(TFT_BL>=0){pinMode(TFT_BL,OUTPUT);digitalWrite(TFT_BL,HIGH);}
}
// Yield to the input loop after each stripe. Never clear the physical panel.
void sendStripe(){
 if(nextRow>=240)return;
 static uint16_t rgb[240*8];
 const uint8_t *p=frame+nextRow*30;
 for(int i=0;i<240*8;i++)rgb[i]=(p[i/8]&(128>>(i%8)))?0xffff:0;
 lcd.startWrite();
 lcd.setAddrWindow(TFT_X_OFFSET,nextRow+TFT_Y_OFFSET,240,8);
 lcd.writePixels(rgb,240*8);
 lcd.endWrite();
 nextRow+=8;
}
