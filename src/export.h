#pragma once
#include "track.h"
#include <stdio.h>
#include <time.h>
#include <string.h>

inline bool utcText(uint32_t ts,char *buf,size_t cap,bool file=false){
 if(!ts)return false;
 time_t t=ts;
 struct tm parts;
#ifdef _WIN32
 if(gmtime_s(&parts,&t))return false;
#else
 if(!gmtime_r(&t,&parts))return false;
#endif
 return strftime(buf,cap,file?"%Y-%m-%d_%H%M%SZ":"%Y-%m-%dT%H:%M:%SZ",&parts)>0;
}
inline void trackName(TrackData data,char *out,size_t cap){
 char stamp[24];
 for(unsigned i=0;i<data.stats.n;i++)if(utcText(data.utc[i],stamp,sizeof stamp,true)){
  snprintf(out,cap,"HikingGPS_%s",stamp);return;
 }
 snprintf(out,cap,"HikingGPS_track");
}
// The sink receives complete fragments and can terminate on disconnect.
template<class Sink> bool writeTrack(TrackData data,bool xml,Sink &sink){
 const Stats &s=data.stats;
 if(!s.n)return false;
 char b[256],name[48];
 trackName(data,name,sizeof name);
 if(xml){
  if(!sink("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gpx version=\"1.1\" creator=\"HikingGPS\" xmlns=\"http://www.topografix.com/GPX/1/1\"><trk><name>")||
     !sink(name)||!sink("</name><trkseg>\n"))return false;
 }else{
  snprintf(b,sizeof b,"{\"name\":\"%s\",\"meters\":%.2f,\"ms\":%lu,\"up\":%.1f,\"down\":%.1f,\"points\":[",name,s.dist,(unsigned long)s.ms,s.up,s.down);
  if(!sink(b))return false;
 }
 for(unsigned i=0;i<s.n;i++){
  const Point &p=data.points[i];
  if(xml){
   if(i&&p.gap&&!sink("</trkseg><trkseg>\n"))return false;
   snprintf(b,sizeof b,"<trkpt lat=\"%.7f\" lon=\"%.7f\">",p.lat/1e7,p.lon/1e7);
   if(!sink(b))return false;
   if(p.z!=INT16_MIN){
    snprintf(b,sizeof b,"<ele>%d</ele>",p.z);
    if(!sink(b))return false;
   }
   char t[24];
   if(utcText(data.utc[i],t,sizeof t)){
    snprintf(b,sizeof b,"<time>%s</time>",t);
    if(!sink(b))return false;
   }
   if(!sink("</trkpt>\n"))return false;
  }else{
   snprintf(b,sizeof b,"%s[%ld,%ld,%d,%u,%lu]",i?",":"",(long)p.lat,(long)p.lon,p.z,unsigned(p.gap),(unsigned long)data.utc[i]);
   if(!sink(b))return false;
  }
 }
 return sink(xml?"</trkseg></trk></gpx>\n":"]}");
}
