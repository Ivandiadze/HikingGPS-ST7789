#include "compass_filter.h"
CompassState compassState=CompassState::WAIT;
bool gyroBridge=false;
int calSeconds=30;
const char* calResult=nullptr;
uint32_t calFinished=0;
#ifndef HOST_TEST
#include <Arduino.h>
#include "config.h"
#include <Wire.h>
#include <TinyGPSPlus.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_BMP085.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <esp_rom_crc.h>

Adafruit_BMP085 bmp;
TinyGPSPlus gps;
TinyGPSCustom statusRMC(gps,"GPRMC",2), qualityGGA(gps,"GPGGA",6);
Preferences prefs;
#endif
#include "portal.h"
Stats st;
uint32_t pointUtc[LIMIT],fixUtc;
ShareState shareState=CLOSED;
uint32_t shareTouched;
QR codes[2];
char networkName[24],networkKey[16];
#ifdef HOST_TEST
bool startPortal(TrackData){return true;}
void stopPortal(){}
void servePortal(){}
#endif
Point path[LIMIT],pos,prevFix;
float altitude=NAN,baseZ=NAN,heading=NAN,volts;
bool active,back,discard,arrived,fixed,dirty,hasPrev,broken=true,flashErr,baro;
int page,target,hits,moving;
uint32_t now,lastFix,lastPoint,lastSave;
#define FSYS LittleFS
const char *draft="/draft", *saved="/saved", *tempFile="/tmp";
uint32_t checksum(){
 uint32_t crc=esp_rom_crc32_le(esp_rom_crc32_le(0,(uint8_t*)&st,sizeof st),(uint8_t*)path,st.n*sizeof(Point));
 return st.version==LEGACY_TRACK?crc:esp_rom_crc32_le(crc,(uint8_t*)pointUtc,st.n*4);
}
bool loadTrack(const char *name){
 st=Stats{};
 if(!FSYS.exists(name)) return true;
 File f=FSYS.open(name,"r"); uint32_t crc;
 if(f && f.read((uint8_t*)&st,sizeof st)==sizeof st && (st.version==Stats{}.version||st.version==LEGACY_TRACK) && st.n<=LIMIT &&
 f.read((uint8_t*)path,st.n*sizeof(Point))==st.n*sizeof(Point) &&
 (st.version==LEGACY_TRACK||f.read((uint8_t*)pointUtc,st.n*4)==st.n*4) &&
 f.read((uint8_t*)&crc,4)==4 && crc==checksum()){
  if(st.version==LEGACY_TRACK){memset(pointUtc,0,st.n*4);st.version=Stats{}.version;}
  return true;
 }
 st=Stats{};return false;
}
bool snapshot(const char *name){
 File f=FSYS.open(tempFile,"w"); uint32_t crc=checksum();
 bool ok=f && f.write((uint8_t*)&st,sizeof st)==sizeof st &&
 f.write((uint8_t*)path,st.n*sizeof(Point))==st.n*sizeof(Point) &&
 f.write((uint8_t*)pointUtc,st.n*4)==st.n*4 && f.write((uint8_t*)&crc,4)==4;
 f.close();
 return ok && FSYS.rename(tempFile,name);
}
void checkpoint(){
 if(!dirty)return;
 flashErr=!snapshot(draft); dirty=flashErr; lastSave=now;
}
double distanceM(Point a,Point b){
 return gps.distanceBetween(a.lat/1e7,a.lon/1e7,b.lat/1e7,b.lon/1e7);
}
float bearing(Point a,Point b){
 return gps.courseTo(a.lat/1e7,a.lon/1e7,b.lat/1e7,b.lon/1e7);
}
bool crossed(Point a,Point b,Point t){
 double d=distanceM(a,b),r=distanceM(a,t),angle=radians(bearing(a,t)-bearing(a,b));
 double s=r*cos(angle);
 return d<30 && s>=0 && s<=d && fabs(r*sin(angle))<=RADIUS;
}
void resetLeg(){
 broken=true; hasPrev=false; hits=moving=0; baseZ=NAN;
}
void appendPoint(bool gap){
 if(st.n>=LIMIT){active=false;return;}
 pos.gap=gap;
 if(!gap)st.dist+=distanceM(path[st.n-1],pos);
 pointUtc[st.n]=fixUtc;
 path[st.n++]=pos; dirty=true; lastPoint=now;
 if(st.n==1 || st.n==LIMIT)checkpoint();
 if(st.n==LIMIT)active=false;
}
void navigate(){
 while(target>0 && (distanceM(pos,path[target])<=RADIUS ||
 (hasPrev && crossed(prevFix,pos,path[target])))) --target;
 hits=(!target && distanceM(pos,path[0])<=HOME_M)?hits+1:0;
 if(hits>=3){arrived=true;active=false;}
}
void recordFix(uint32_t dt,float speed){
 if(broken){
   appendPoint(true);broken=false;baseZ=altitude;return;
 }
 if(speed<MIN_SPEED || speed>MAX_SPEED || !hasPrev || distanceM(prevFix,pos)>MAX_SPEED*dt/1000+5){
   moving=0;return;
 }
 if(++moving<2)return;
 st.ms+=dt;dirty=true;
 if(isfinite(altitude)){
   if(!isfinite(baseZ))baseZ=altitude;
   float dz=altitude-baseZ;
   if(fabs(dz)>=ALT_STEP){if(dz>0)st.up+=dz;else st.down-=dz;baseZ=altitude;}
 }
 float d=distanceM(path[st.n-1],pos);
 if(d>=STEP_M || (now-lastPoint>=STEP_MS && d>=4))appendPoint(false);
}
#include "sky.h"
uint32_t searchStart;
void loseFix(){sky.lost();fixed=false;resetLeg();}
#ifndef HOST_TEST
void readGPS(){
 while(Serial1.available()){
   char ch=Serial1.read();sky.feed(ch);
   if(!gps.encode(ch))continue;
   if((statusRMC.isUpdated() && statusRMC.value()[0]!='A') ||
      (qualityGGA.isUpdated() && atoi(qualityGGA.value())==0))loseFix();
   if(!gps.speed.isUpdated())continue;
   float speed=gps.speed.mps();
   if(!gps.location.isValid() || gps.location.age()>500 || gps.hdop.age()>4000 ||
      gps.hdop.hdop()>3 || gps.satellites.value()<4){loseFix();continue;}
   uint32_t dt=now-lastFix;
   if(dt>FIX_MS)loseFix();
   pos={(int32_t)round(gps.location.lat()*1e7),(int32_t)round(gps.location.lng()*1e7),
        int16_t(isfinite(altitude)?round(altitude):INT16_MIN),0};
   fixUtc=gps.date.isValid() && gps.time.isValid() && gps.date.age()<500 && gps.time.age()<500 ?
     gpsEpoch(gps.date.year(),gps.date.month(),gps.date.day(),gps.time.hour(),gps.time.minute(),gps.time.second()):0;
   fixed=true;sky.good();lastFix=now;
   if(active){
     if(back)navigate();else recordFix(dt,speed);
     prevFix=pos;hasPrev=true;
   }
 }
 if(fixed && now-lastFix>FIX_MS)loseFix();
}
#include "magnetometer.h"
#include "attitude.h"

CompassFilter fusion;
bool gyroEnabled,gyroOK;
uint8_t imu,mag;
bool probe(int a){Wire.beginTransmission(a);return Wire.endTransmission()==0;}
bool reg(int a,int r,int v){Wire.beginTransmission(a);Wire.write(r);Wire.write(v);return Wire.endTransmission()==0;}
bool fetch(int a,int r,uint8_t *b,int n){
 Wire.beginTransmission(a);Wire.write(r);
 if(Wire.endTransmission(false)||Wire.requestFrom(a,n)!=n)return false;
 return Wire.readBytes(b,n)==n;
}
int ident(int a,int r){uint8_t v;return fetch(a,r,&v,1)?v:-1;}
#include "ellipsoid.h"
struct LegacyCalibration {float offset[3],gain[3];uint8_t chip;};
MagCalibration cal={};
EllipsoidFit fitData;
bool calibrating,ellipsoidActive;
uint32_t started;
void loadCalibration(){
 MagCalibration savedCal={};
 if(prefs.getBytesLength("mag3d")==sizeof savedCal &&
    prefs.getBytes("mag3d",&savedCal,sizeof savedCal)==sizeof savedCal &&
    savedCal.chip==mag && savedCal.valid()){
  cal=savedCal;ellipsoidActive=true;return;
 }
 LegacyCalibration old={};
 if(prefs.getBytesLength("cal")!=sizeof old ||
    prefs.getBytes("cal",&old,sizeof old)!=sizeof old || old.chip!=mag)return;
 for(int i=0;i<3;i++){
  savedCal.center[i]=old.offset[i];
  for(int j=0;j<3;j++)savedCal.matrix[i][j]=i==j?old.gain[i]:0;
 }
 savedCal.chip=old.chip;
 if(savedCal.valid())cal=savedCal;
}
void startCalibration(){
 fitData.count=0;fitData.rms=0;
 calResult=nullptr;calibrating=true;started=now;calSeconds=30;
 fusion.angle=NAN;
 Serial.println("MAGCAL START");
}
void finishCalibration(){
 calibrating=false;
 MagCalibration next={};
 calResult=fitData.fit(mag,next);
 if(next.valid()){
  if(prefs.putBytes("mag3d",&next,sizeof next)==sizeof next){
   cal=next;ellipsoidActive=true;
  }else calResult="STORAGE";
 }
 calFinished=now;
 Serial.printf("MAGCAL RESULT=%s N=%d RMS=%.4f\n",calResult,fitData.count,fitData.rms);
}
void sensorsBegin(){
 // The IMU can still be waking up when the ESP32 resets.
 for(int attempt=0;attempt<5 && !gyroEnabled;attempt++){
  if(attempt)delay(50);
  for(int a:{0x68,0x69}){
   if(!probe(a) || ident(a,117)!=0x68 || !reg(a,107,0))continue;
   delay(30);
   if(!reg(a,106,0) || !reg(a,55,2))continue;
   delay(10);
   imu=a;
   // 42 Hz DLPF, 1 kHz / 10, +/-500 dps, +/-2 g.
   gyroEnabled=reg(a,108,0) && reg(a,26,3) && reg(a,25,9) &&
               reg(a,27,8) && reg(a,28,0) && ident(a,27)==8;
   if(gyroEnabled)break;
  }
 }
 for(int a=8;a<120;a++)if(probe(a))Serial.printf("I2C %02X\n",a);
 mag=Magnetometer::begin(ident,reg);
 Serial.printf("MAG=%02X MODEL=%s\n",mag,Magnetometer::name(mag));
 baro=ident(119,208)==0x55 && bmp.begin(BMP085_STANDARD);
 prefs.begin("hike",false);
 loadCalibration();
 if(imu && mag && !digitalRead(MODE_PIN)){now=millis();startCalibration();}
}
float acc[3],rate[3],raw[3],bodyMag[3];
bool imuOK,magOK;
const char* magStatus="ABSENT";
CompassState event=CompassState::OK;
void updateGyro(){
 uint8_t b[14];
 imuOK=imu && fetch(imu,59,b,14);
 gyroOK=gyroEnabled && imuOK;
 if(!imuOK){fusion.disconnect();event=CompassState::SENSOR;return;}
 for(int i=0;i<3;i++){
  int k=2*(abs(AXIS[i])-1),sign=AXIS[i]<0?-1:1;
  acc[i]=caseAccel(i,int16_t(b[k]*256+b[k+1])/16384.f);
  rate[i]=sign*int16_t(b[k+8]*256+b[k+9])/CompassFilter::scale;
 }
 if(gyroOK){
  fusion.predict(now,acc,rate);
  if(fusion.state!=CompassState::OK)event=fusion.state;
 }
}
void compass(){
 for(float &v:bodyMag)v=NAN;
 heading=NAN;
 compassState=CompassState::SENSOR;
 magOK=mag && Magnetometer::sample(mag,fetch,raw,&magStatus);
 if(calibrating){
  if(magOK)fitData.add(raw);
  calSeconds=30-int((now-started)/1000);
  if(now-started>=30000)finishCalibration();
  return;
 }
 if(!imuOK || !magOK)return;
 fusion.checkMotion(raw);
 if(cal.chip!=mag){compassState=CompassState::CAL;return;}
 float corrected[3];
 cal.apply(raw,corrected);
 caseField(corrected,bodyMag);
 if(gyroOK && fusion.state!=CompassState::OK){
  compassState=fusion.state;return;
 }
 compassState=tiltHeading(gyroOK?fusion.gravity:acc,bodyMag,heading);
}
void updateHeading(){
 compass();
 bool magnetic=isfinite(heading);
 heading=fusion.correct(now,heading,gyroOK && !calibrating && cal.chip==mag && mag);
 gyroBridge=!magnetic && isfinite(heading);
 static uint32_t lastGood=0;
 CompassState reason=compassState;
 if(isfinite(heading))lastGood=now;
 else if(now-lastGood<300)compassState=CompassState::WAIT;
 // One report per UI cycle, including transient events between frames.
 if(Serial){
  const float *v=gyroOK?fusion.gravity:acc;
  float roll=imuOK?degrees(atan2f(v[1],v[2])):NAN;
  float pitch=imuOK?degrees(atan2f(v[0],hypotf(v[1],v[2]))):NAN;
  Serial.printf("IMU t=%lu A=%.3f,%.3f,%.3f W=%.2f,%.2f,%.2f M=%.0f,%.0f,%.0f H=%.1f SRC=%s WHY=%s EVT=%s MAGSTAT=%s QUIET=%d REST=%.3f FS_DPS=%d ROLL=%.2f PITCH=%.2f YAW=%.2f MC=%.4f,%.4f,%.4f\n",
    now,imuOK?acc[0]:NAN,imuOK?acc[1]:NAN,imuOK?acc[2]:NAN,
    gyroOK?rate[0]:NAN,gyroOK?rate[1]:NAN,gyroOK?rate[2]:NAN,
    magOK?raw[0]:NAN,magOK?raw[1]:NAN,magOK?raw[2]:NAN,heading,
    gyroBridge?"GYRO":!magnetic?"NONE":gyroOK&&fusion.ready?"FUSED":"MAG",
    calibrating?"CALIBRATING":compassReason(reason),compassReason(event),magStatus,fusion.quiet,fusion.restG,gyroEnabled?500:0,
    roll,pitch,heading,bodyMag[0],bodyMag[1],bodyMag[2]);
 }
 event=CompassState::OK;
}
void sample(){
 unsigned mv=analogReadMilliVolts(BAT_PIN);
 volts=mv?mv*BAT_GAIN/1000:NAN;
 if(baro){
  float z=bmp.readAltitude(QNH);
  if(z>-600 && z<9500) altitude=isfinite(altitude)?altitude+(z-altitude)/FILTER_SEC:z;
  else altitude=NAN;
 }
 Serial.printf("UP=%lu SKY=%d USED=%d HDOP=%.2f MODE=%d ",now/1000,sky.view()?sky.visible:-1,
               sky.gga()?sky.used:-1,sky.gga()?sky.hdop:-1.f,sky.gotGsa&&sky.fresh(sky.lastGsa)?sky.mode:-1);
 Serial.printf("CAL=%s N=%d ",ellipsoidActive?"ELLIPSOID":cal.chip?"LEGACY":"NONE",fitData.count);
 Serial.printf("TFT_INIT=1 FS=%d ROT=%d ",FSYS.totalBytes()>0,TFT_ROTATION);
 Serial.printf("GYRO=%s HDG=%.1f ",!gyroEnabled?"OFF":!gyroOK?"ERROR":fusion.ready?"READY":"WAIT",heading);
 Serial.printf("MPU=%02X MAG=%02X BMP=%d NMEA=%lu fix=%d V=%.3f points=%u\n",imu,mag,baro,gps.charsProcessed(),fixed,volts,st.n);
}

#else
bool calibrating;
#endif
bool finish(bool removeDraft){
 if(!removeDraft && !snapshot(saved)){flashErr=true;return false;}
 if(FSYS.exists(draft)&&!FSYS.remove(draft)){flashErr=true;return false;}
 dirty=flashErr=false;page=0;resetLeg();return true;
}
#include "controls.h"
#include "screens.h"

#ifndef HOST_TEST
#include "panel.h"
bool mounted;
void setup(){
 Serial.begin(115200);
 Serial1.setRxBufferSize(4096);
 searchStart=millis();
 Serial1.begin(BAUD,SERIAL_8N1,GPS_RX,-1);
 pinMode(MODE_PIN,INPUT_PULLUP);pinMode(ACTION_PIN,INPUT_PULLUP);
 analogSetPinAttenuation(BAT_PIN,ADC_11db);
 Wire.begin(SDA_PIN,SCL_PIN,400000);Wire.setTimeOut(12);
 beginPanel();
 Serial.printf("ZJY-IPS130-V2.0 SPI3 SCLK=%d MOSI=%d RES=%d DC=%d CS=%d BLK=%d pixelHz=%u rotation=%d\n",
               TFT_SCLK,TFT_MOSI,TFT_RST,TFT_DC,TFT_CS,TFT_BL,TFT_HZ,TFT_ROTATION);
 sensorsBegin();
 mounted=FSYS.begin(false);
 flashErr=!mounted || !loadTrack(draft);
}
void loop(){
 static uint32_t ui=0,sense=0;
 now=millis();readGPS();
 if(calResult && now-calFinished>=3500)calResult=nullptr;
 // Explicit local USB command, accepted only outside recording and navigation.
 static char cmd[16];
 static unsigned len=0;
 while(Serial.available()){
  int ch=Serial.read();
  if(ch=='\r'||ch=='\n'){
   if(len==8 && !memcmp(cmd,"WIFI OFF",8) && shareState!=CLOSED)endShare();
   if(len==8 && !memcmp(cmd,"WIFI GPX",8) && mounted && shareState==CLOSED && !calibrating && !calResult)beginShare();
   if(len==7 && shareState==CLOSED && !memcmp(cmd,"CAL MAG",7) && !active && !back && !calibrating &&
      menu==NORMAL && imu && mag)startCalibration();
   len=0;
  }else if(len<sizeof cmd)cmd[len++]=char(ch);
 }
 if(mounted && !calResult)buttons();
 serviceShare();
 if(dirty && now-lastSave>=SAVE_MS)checkpoint();
 if(now-sense>=1000){sense=now;sample();}
 static uint32_t gyroTick=0;
 if(now-gyroTick>=20){gyroTick=now;updateGyro();}
 if(now-ui>=100){
  ui=now;updateHeading();
  if(nextRow==240){draw();nextRow=0;}
 }
 sendStripe();
 delay(1);
}

#endif
