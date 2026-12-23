#define STATUS_PREVIEW
#include "host.cpp"
#include "../src/export.h"

static void chord(unsigned hold){
 keys[1]=keys[3]=true;tick(1);tick(30);tick(hold);
 keys[1]=keys[3]=false;tick(1);tick(30);
}
int main(){
 assert(gpsEpoch(2024,2,29,12,34,56)==1709210096);
 assert(!gpsEpoch(2025,2,29,0,0,0));
 st=Stats{};st.version=LEGACY_TRACK;st.n=1;
 path[0]={-123456789,1234567,INT16_MIN,1};
 File old=LittleFS.open(saved,"w");
 uint32_t crc=checksum();
 old.write((uint8_t*)&st,sizeof st);old.write((uint8_t*)path,sizeof(Point));
 old.write((uint8_t*)&crc,4);pointUtc[0]=123;
 assert(loadTrack(saved)&&st.n==1&&!pointUtc[0]&&st.version==Stats{}.version);
 st.n=LIMIT;
 for(int i=1;i<LIMIT;i++){
  path[i]={100000000+i,200000000-i,int16_t(i%200-40),uint16_t(i==37)};
  pointUtc[i]=gpsEpoch(2024,2,29,12,34,56)+i-1;
 }
 assert(snapshot(draft));pointUtc[1]=0;
 assert(loadTrack(draft)&&st.n==LIMIT&&pointUtc[1]==1709210096);
 TrackData data{st,path,pointUtc};
 for(int xml=0;xml<2;xml++){
  FILE *out=fopen(xml?".pio/test.gpx":".pio/test.json","wb");assert(out);
  auto sink=[out](const char *s){return fputs(s,out)>=0;};
  assert(writeTrack(data,xml,sink));fclose(out);
 }
 auto abort=[](const char*){return false;};
 assert(!writeTrack(data,true,abort));
 chord(2900);assert(shareState==CLOSED&&!active&&!back&&!pending);
 chord(3000);assert(shareState==JOIN_NETWORK&&st.n==LIMIT);
 press(3);assert(shareState==CLOSED&&!pending);
 openMenu(SAVED);press(1);press(1);tick(350);press(3);
 assert(shareState==JOIN_NETWORK&&menu==SAVED);
 tick(SHARE_IDLE);serviceShare();assert(shareState==CLOSED&&st.n==LIMIT);
 openMenu(NORMAL);active=true;chord(3200);assert(active&&shareState==PAUSE_FIRST);
 press(3);active=false;
 LittleFS.get(draft).data[sizeof(Stats)+LIMIT*sizeof(Point)+4]^=1;
 assert(!loadTrack(draft)&&st.n==0);
 chord(3000);assert(borrowed&&st.n==1);
 press(3);assert(!st.n&&!borrowed&&LittleFS.exists(saved));
 puts("Export controls, timeout, CRC, legacy and full track OK");
}
