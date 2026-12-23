#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <qrcode.h>
#include "portal.h"
#include "export.h"
#include "web_gz.h"

namespace {
WebServer server(80);
DNSServer dns;
QR *drawing;
bool started=false,registered=false,closing=false;
uint32_t closeAt;
const char url[]="http://192.168.4.1/";
const Stats *stats;
const Point *points;
const uint32_t *times;

void captureCode(esp_qrcode_handle_t code){
 int n=esp_qrcode_get_size(code);
 if(n<21||n>37)return;
 drawing->size=n;
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
  int k=y*n+x;
  if(esp_qrcode_get_module(code,x,y))drawing->bits[k/8]|=1<<(k%8);
 }
}
bool encodeQR(QR &out,const char *s){
 out=QR{};drawing=&out;
 esp_qrcode_config_t cfg=ESP_QRCODE_CONFIG_DEFAULT();
 cfg.display_func=captureCode;
 cfg.max_qrcode_version=5;
 cfg.qrcode_ecc_level=ESP_QRCODE_ECC_MED;
 return esp_qrcode_generate(&cfg,s)==ESP_OK && out.size;
}
void touch(){
 shareTouched=millis();
 server.sendHeader("Cache-Control","no-store");
}
void home(){
 touch();
 server.sendHeader("Content-Encoding","gzip");
 Serial.println("EXPORT PAGE");
 server.send_P(200,"text/html; charset=utf-8",(const char*)webGz,sizeof webGz);
}

struct Chunk {
 char buf[1200];
 size_t used=0;
 bool flush(){
  if(!server.client().connected())return false;
  if(used)server.sendContent(buf,used);
  used=0;
  return server.client().connected();
 }
 bool operator()(const char *s){
  size_t len=strlen(s);
  if(len>sizeof buf)return false;
  if(used+len>sizeof buf&&!flush())return false;
  memcpy(buf+used,s,len);used+=len;
  return true;
 }
};
void sendTrack(bool xml){
 touch();
 if(!stats->n){server.send(404,"text/plain","No recorded track");return;}
 TrackData track{*stats,points,times};
 if(xml){
  char name[48];
  trackName(track,name,sizeof name);
  server.sendHeader("Content-Disposition",String("attachment; filename=\"")+name+".gpx\"");
 }
 server.setContentLength(CONTENT_LENGTH_UNKNOWN);
 server.send(200,xml?"application/gpx+xml":"application/json","");
 static Chunk chunk;
 chunk.used=0;
 if(writeTrack(track,xml,chunk)&&chunk.flush()){
  server.sendContent("");
  Serial.println(xml?"EXPORT GPX SENT":"EXPORT JSON SENT");
 }
 shareTouched=millis();
}
void routes(){
 server.on("/",HTTP_GET,home);
 server.on("/track.json",HTTP_GET,[]{sendTrack(false);});
 server.on("/track.gpx",HTTP_GET,[]{sendTrack(true);});
 server.on("/disconnect",HTTP_POST,[]{
  if(server.arg("confirm")!="stop"){server.send(400);return;}
  server.send(200,"text/plain","OK");closing=true;closeAt=millis();
 });
 server.on("/favicon.ico",HTTP_GET,[]{server.send(204);});
 server.onNotFound([]{
  server.sendHeader("Location",url);
  server.send(302,"text/plain","Open http://192.168.4.1/");
 });
 registered=true;
}
}
bool startPortal(TrackData data){
 stats=&data.stats;points=data.points;times=data.utc;
 WiFi.persistent(false);
 if(!WiFi.mode(WIFI_AP))return false;
 // Radio enabled before sampling the hardware RNG. No credentials in the log.
 uint8_t rnd[14];esp_fill_random(rnd,sizeof rnd);
 snprintf(networkName,sizeof networkName,"HikingGPS-%02X%02X",rnd[0],rnd[1]);
 const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
 for(int i=0;i<12;i++)networkKey[i]=alphabet[rnd[i+2]&31];
 networkKey[12]=0;
 char wifi[88];
 snprintf(wifi,sizeof wifi,"WIFI:T:WPA;S:%s;P:%s;;",networkName,networkKey);
 IPAddress addr(192,168,4,1);
 if(!encodeQR(codes[0],wifi)||!encodeQR(codes[1],url)||
    !WiFi.softAPConfig(addr,addr,IPAddress(255,255,255,0))||
    !WiFi.softAP(networkName,networkKey,6,0,1)){
  WiFi.mode(WIFI_OFF);return false;
 }
 if(!registered)routes();
 dns.start(53,"*",addr);
 server.begin();started=true;closing=false;
 shareTouched=millis();
 Serial.printf("EXPORT ON points=%u QR=%u/%u heap=%u\n",stats->n,codes[0].size,codes[1].size,ESP.getFreeHeap());
 return true;
}
void stopPortal(){
 if(!started)return;
 dns.stop();server.stop();WiFi.softAPdisconnect(true);WiFi.mode(WIFI_OFF);
 started=false;memset(networkKey,0,sizeof networkKey);memset(codes,0,sizeof codes);
 Serial.println("EXPORT OFF");
}
void servePortal(){
 if(!started)return;
 dns.processNextRequest();
 server.handleClient();
 if(shareState==JOIN_NETWORK&&WiFi.softAPgetStationNum()){
  shareState=OPEN_LINK;shareTouched=millis();
  Serial.println("EXPORT CONNECTED");
 }else if(shareState==OPEN_LINK&&!WiFi.softAPgetStationNum())shareState=JOIN_NETWORK;
 if(closing&&millis()-closeAt>700)shareState=CLOSED;
}
