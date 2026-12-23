#define HOST_TEST
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#undef NDEBUG
#include <assert.h>
#undef assert
#define assert(x) do { if(!(x)){printf("FAILED %d %s\n",__LINE__,#x);exit(1);} } while(0)
#include <initializer_list>
#include "../src/config.h"
template<class T>T min(T a,T b){return a<b?a:b;}
template<class T>T max(T a,T b){return a>b?a:b;}
#define constrain(x,a,b) min(max((x),(a)),(b))
#define radians(x) ((x)*0.017453292519943295)
bool keys[4];
int digitalRead(int i){return !keys[i];}
#ifdef _WIN32
char *strsep(char **p,const char *delim){
 char *s=*p,*q=strpbrk(s,delim);if(q)*q++=0;*p=q;return s;
}
#endif
struct Geo{
 double distanceBetween(double a,double b,double c,double d){
  return hypot(c-a,remainder(d-b,360)*cos(radians(a)))*111195;
 }
 float courseTo(double a,double b,double c,double d){
  return fmod(atan2(remainder(d-b,360)*cos(radians(a)),c-a)/radians(1)+360,360);
 }
} gps;
uint32_t esp_rom_crc32_le(uint32_t c,uint8_t *p,size_t n){
 c=~c;
 while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320:0);}
 return ~c;
}
struct Blob{uint8_t data[66000];size_t n;};
struct File{
 Blob *b;size_t cursor;
 operator bool(){return b!=nullptr;}
 size_t read(uint8_t *p,size_t n){
  n=min(n,b->n-cursor);memcpy(p,b->data+cursor,n);cursor+=n;return n;
 }
 size_t write(uint8_t *p,size_t n){
  assert(b->n+n<=sizeof b->data);memcpy(b->data+b->n,p,n);b->n+=n;return n;
 }
 void close(){}
};
struct MemoryFS{
 Blob files[3];bool fail;
 Blob &get(const char *s){return files[s[1]=='d'?0:s[1]=='s'?1:2];}
 bool exists(const char *s){return get(s).n!=0;}
 File open(const char *s,const char *mode){
  if(*mode=='w')get(s).n=0;
  return {fail?nullptr:&get(s),0};
 }
 bool remove(const char *s){if(fail)return false;get(s).n=0;return true;}
 bool rename(const char *s,const char *d){get(d)=get(s);return remove(s);}
} LittleFS;
#include "../src/main.cpp"
static_assert(sizeof(Stats)==24&&sizeof(Point)==12&&sizeof(frame)==7200,"layout");
Point xy(double x,double y,int z=0,int gap=0){
 return {int32_t(round(y/.0111195)),int32_t(round(x/.0111195)),int16_t(z),uint16_t(gap)};
}
void tick(unsigned dt){now+=dt;buttons();}
void press(int pin,int ms=40){
 keys[pin]=true;tick(1);tick(30);tick(ms);keys[pin]=false;tick(1);tick(30);
}
void tap(){press(ACTION_PIN);tick(301);}
void twice(){press(3);press(3);}
// Validate the real stripe conversion and window sequence with a capture sink.
enum {SPI_MODE0=0,SPI_MODE3=3,OUTPUT,HIGH};
struct SpiSink {
 int phase=0;
 void begin(int clk,int miso,int mosi,int cs){
  assert(phase==0&&clk==7&&miso==-1&&mosi==10&&cs==-1);
  phase=1;
 }
 void setDataMode(int mode){assert(phase==1&&mode==SPI_MODE3);phase=2;}
} SPI;
void pinMode(int,int){assert(false);} // No BLK GPIO on the factory module.
void digitalWrite(int,int){assert(false);}
struct Adafruit_ST7789 {
 int row=0;
 Adafruit_ST7789(SpiSink *bus,int cs,int dc,int rst){
  assert(bus==&SPI&&cs==-1&&dc==20&&rst==21);
 }
 void init(int w,int h,int mode){
  assert(SPI.phase==2&&w==240&&h==240&&mode==SPI_MODE3);
  SPI.phase=3;
 }
 void setRotation(int rotation){assert(SPI.phase==3&&rotation==2);SPI.phase=4;}
 void setSPISpeed(unsigned hz){assert(SPI.phase==4&&hz==20000000);SPI.phase=5;}
 void startWrite(){assert(SPI.phase==5);}
 void endWrite(){}
 void setAddrWindow(int x,int y,int w,int h){
  assert(x==TFT_X_OFFSET&&y==row+TFT_Y_OFFSET&&w==240&&h==8);
 }
 void writePixels(uint16_t *p,int n){
  assert(n==1920);
  for(int k=0;k<n;k++){
   int i=row*240+k;
   assert(p[k]==((frame[i/8]&(128>>(i%8)))?65535:0));
  }
  row+=8;
 }
};
#include "../src/panel.h"
void feedSentence(const char *s){
 uint8_t c=0;sky.feed('$');
 while(*s){c^=*s;sky.feed(*s++);}
 char end[8];snprintf(end,sizeof end,"*%02X\r",c);
 for(char *p=end;*p;p++)sky.feed(*p);
}
void checks(){
 keys[3]=true;tick(1);keys[3]=false;tick(20);tick(350);assert(!active&&!pending);
 for(int i=1;i<=5;i++){press(1);assert(page==i%5);}
 tap();assert(active);pos=xy(0,0);recordFix(1000,1);assert(st.n==1);
 fixed=true;page=2;for(int i=1;i<=5;i++){press(3,800);assert(zoomLevel==i%5&&active);}
 fixed=false;zoomLevel=3;press(3,800);assert(!zoomLevel&&active);
 tap();assert(!active);tap();pos=xy(200,0);recordFix(1000,1);
 assert(st.n==2&&path[1].gap&&st.dist==0&&!st.ms);
 twice();assert(menu==STOP&&!active);press(1,800);assert(active);
 twice();tick(301);LittleFS.fail=true;press(3);assert(menu==STOP&&flashErr);
 LittleFS.fail=false;press(3);assert(menu==SAVED&&LittleFS.exists(saved)&&!LittleFS.exists(draft));
 press(1);tick(301);press(3);assert(!st.n&&menu==NORMAL);
 tap();pos=xy(10,0);recordFix(1000,1);st=Stats{};assert(loadTrack(draft)&&st.n==1);
 twice();press(1);tick(301);press(3);assert(menu==CONFIRM_DELETE&&!discard);
 press(1,800);assert(menu==STOP);press(1);tick(301);press(3);press(1);tick(301);
 LittleFS.fail=true;press(3);assert(flashErr&&menu==CONFIRM_DELETE&&LittleFS.exists(draft));
 LittleFS.fail=false;press(3);assert(!st.n&&!LittleFS.exists(draft)&&LittleFS.exists(saved));
 press(1,800);assert(back&&target==1);pos=path[1];navigate();assert(!target);
 pos=path[0];navigate();navigate();assert(!arrived);navigate();assert(arrived);
 twice();assert(!back&&!st.n);st.n=LIMIT-1;active=true;appendPoint(true);
 assert(!active&&st.n==LIMIT&&loadTrack(draft)&&st.n==LIMIT);
 LittleFS.get(draft).data[30]^=1;assert(!loadTrack(draft)&&!st.n);
 for(int a:{0,90,180,270,359,1}){
  memset(frame,0,sizeof frame);pointerBox(14,90,100,184,a);
  int x=57+round(29*sin(radians(a))),y=137-round(29*cos(radians(a)));
  assert(frame[y*30+x/8]&(128>>(x%8)));
 }
 auto lit=[](int x,int y){return (frame[y*30+x/8]&(128>>(x%8)))!=0;};
 memset(frame,0,sizeof frame);
 compassNeedle();
 assert(lit(80,101)&&lit(80,120)&&lit(80,142)&&!lit(80,162)&&lit(80,179));
 uint8_t needle[7200];memcpy(needle,frame,sizeof frame);
 for(int h=0;h<360;h++){
  memset(frame,0,sizeof frame);
  compassDial(h);
  for(int y=101;y<=179;y++)for(int x=69;x<=91;x++)
   assert(lit(x,y)==bool(needle[y*30+x/8]&(128>>(x%8))));
  // Every major tick must track its bearing, including between cardinals.
  for(int d=0;d<360;d+=30){
   float a=radians(d-h);
   assert(lit(80+roundf(62*sinf(a)),142-roundf(62*cosf(a))));
  }
 }
 const char *cardinals[]={"N","E","S","W"};
 for(int i=0;i<4;i++){
  memset(frame,0,sizeof frame);
  compassDial(i*90);
  uint8_t dial[7200];memcpy(dial,frame,sizeof frame);
  memset(frame,0,sizeof frame);
  textBox(72,83,88,97,17,100,1,cardinals[i]);
  textBox(20,135,36,149,17,100,1,cardinals[(i+3)%4]);
  for(int y=83;y<=149;y++)for(int x=20;x<=88;x++)
   if((x>=72&&y<=97)||(x<=36&&y>=135))
    assert(lit(x,y)==bool(dial[y*30+x/8]&(128>>(x%8))));
 }
 puts("Fixed needle, rotating ticks and cardinal bearings OK");
 assert(!strcmp(angleText(359.9),"000~")&&wrap360(1-359)==2);
 pos=xy(0,0);path[0]=xy(-100,0);heading=315;fixed=back=true;st.n=1;target=0;
 assert(fabs(direction()-315)<.01);target=-1;assert(!validTarget());
 path[0].z=-120;assert(profileRange()&&zLow<zHigh);profile();
 path[1]=path[0];st.n=2;assert(profileRange());profile();
 path[0].lon=1799999900;path[1].lon=-1799999900;fixed=false;
 trail::draw(false);assert(trail::scale>4);
 sky.good();sky.good();assert(!sky.acquired);sky.lost();sky.good();sky.good();sky.good();assert(sky.acquired);
 feedSentence("GPGSV,2,1,05,01,00,000,25,02,00,000,26,03,00,000,27,04,00,000,28");
 assert(!sky.view());
 feedSentence("GPGSV,2,2,05,05,00,000,41");
 assert(sky.view()&&sky.visible==5&&sky.cn[4]==41);
 now+=5500;assert(!sky.view());
 feedSentence("GPGSV,2,2,05,05,00,000,41");assert(!sky.view());
 feedSentence("GPGSV,1,1,04,01,12,123,,02,15,222,31,03,22,123,24,04,15,078,");
 assert(sky.view()&&sky.visible==4&&sky.cn[0]==0&&sky.cn[1]==31&&sky.cn[2]==24&&sky.cn[3]==0);
 now+=5500;
 feedSentence("GPGSV,1,1,01,01,12,123");
 assert(!sky.view());
 feedSentence("GPGSV,1,1,01,01,12,123,");
 assert(sky.view()&&sky.visible==1&&sky.cn[0]==0);
 feedSentence("GPGGA,120000.00,,,,,0,00,99.99,,,,,,");
 assert(sky.gga()&&sky.used==0&&isnan(sky.gpsAlt));
 puts("Empty and truncated NMEA satellite fields OK");
 beginPanel();assert(SPI.phase==5&&TFT_BL==-1);puts("Factory ZJY SPI pins, mode, 180 degree rotation and init order OK");
 puts("Controls, storage, navigation, geometry and freshness OK");
}
void setupCase(int n){
 st=Stats{};st.dist=12340;st.ms=9979000;st.up=328;st.down=286;st.n=2;
 path[0]=xy(0,-1260);path[1]=xy(-100,0);pos=xy(0,0);target=1;
 altitude=785;heading=315;volts=4.08;percent=-1;zoomLevel=0;
 active=fixed=true;back=discard=flashErr=calibrating=arrived=false;
 menu=NORMAL;page=0;sky=Sky{};now=0;searchStart=0;
 sky.received=sky.acquired=sky.gotGga=sky.gotGsa=true;
 sky.mode=3;sky.gpsAlt=785;sky.used=9;sky.hdop=.9;
 switch(n){
 case 1:percent=97;break;
 case 2:case 30:case 41:
  back=true;percent=97;
  if(n==30){heading=NAN;path[1]=xy(-70,70);}
  if(n==41){heading=5;path[0]=xy(0,-1110);path[1]=xy(-86.0,-63.9);path[2]=xy(20,30,0,1);st.n=3;}
  break;
 case 4:case 37:page=1;if(n==37){heading=NAN;compassState=CompassState::CAL;}break;
 case 5:case 55:page=3;altitude=1273;st.up=n==5?785:705;st.down=242;break;
 case 7:case 33:case 49:st.n=0;active=false;fixed=n!=33;flashErr=n==49;break;
 case 8:case 56:sky.gotGga=false;if(n==56)altitude=volts=NAN;break;
 case 9:case 28:active=false;if(n==28)st.n=LIMIT;break;
 case 10:case 11:case 50:menu=STOP;discard=n==11;flashErr=n==50;break;
 case 12:case 25:case 54:menu=CONFIRM_DELETE;discard=n!=12;flashErr=n==54;break;
 case 13:case 14:menu=SAVED;discard=n==14;break;
 case 21:case 44:case 45:case 46:
  st.n=0;active=sky.acquired=false;fixed=n>=45;sky.received=n!=44;sky.streak=n-44;
  now=n==21?0:(n-38)*1000;sky.lastNmea=now;break;
 case 23:case 24:case 42:case 43:case 47:case 48:
  page=4;pos={475000000,112000000,0,0};fixed=n!=24&&n!=48;
  if(!fixed)sky.used=0;
  if(n==42)sky.mode=2;
  if(n==43)sky.gotGsa=false;
  break;
 case 26:calibrating=true;break;
 case 27:arrived=true;break;
 case 29:case 53:active=false;fixed=n==29;back=true;break;
 case 31:case 32:fixed=false;back=n==32;break;
 case 34:page=2;st.n=0;break;
 case 35:case 36:page=3;if(n==35)st.n=0;else path[0].z=path[1].z=INT16_MIN;break;
 case 38:page=2;zoomLevel=1;fixed=false;break;
 case 58:back=true;break;
 case 59:back=true;path[0]=xy(0,-340);volts=NAN;break;
 case 57:st.dist=123450;st.ms=360000000;altitude=-120;percent=100;break;
 }
}
#ifndef STATUS_PREVIEW
#include "fixtures.inc"
int main(){
 checks();
 setupCase(26);
 calResult="OK";draw();
 calResult="COVERAGE";draw();calResult=nullptr;
 setupCase(37);
 uint8_t previous[7200]={};
 for(auto reason:{CompassState::CAL,CompassState::TILT,CompassState::SENSOR,CompassState::MOTION,CompassState::FIELD,CompassState::LIMIT,CompassState::WAIT}){
  compassState=reason;
  draw();
  assert(memcmp(frame,previous,sizeof previous));
  memcpy(previous,frame,sizeof previous);
 }
 setupCase(4);draw();memcpy(previous,frame,sizeof previous);
 gyroBridge=true;draw();assert(memcmp(frame,previous,sizeof previous));gyroBridge=false;
 puts("Compass warnings and gyro-only indicator OK");
 FILE *file=fopen("frames.raw","wb");assert(file);
 for(int n=1;n<=59;n++){
  setupCase(n);fixture(n);
  if(n==6){memset(frame,0,sizeof frame);view_pause_legacy();}else draw();
  if(n>=15&&n<=20){int bars[]={200,10,20,100,200,200};assert(trail::bar==bars[n-15]);}
  if(n==24)assert(!strcmp(field_lat(),"--")&&!strcmp(field_lon(),"--")&&!geometry());
  if(n==42)assert(!strcmp(field_gps_alt(),"ALT  --"));
  if(n==41)assert(acrossGap());
  if(n==3)assert(trail::bar==500&&lroundf(trail::scale*trail::bar)==70);
  if(n==59)assert(!strcmp(field_unit(),"m")&&!strcmp(field_home(),"340"));
  if(n==57)assert(!strcmp(field_elapsed(),"100:00"));
  lcd.row=nextRow=0;
  for(int j=0;j<30;j++)sendStripe();
  assert(lcd.row==240&&nextRow==240);
  assert(fwrite(frame,1,sizeof frame,file)==sizeof frame);
  if(n!=6){uint8_t buf[7200];memcpy(buf,frame,sizeof buf);memset(frame,255,sizeof frame);draw();assert(!memcmp(frame,buf,sizeof buf));}
 }
 fclose(file);
}

#endif // STATUS_PREVIEW
