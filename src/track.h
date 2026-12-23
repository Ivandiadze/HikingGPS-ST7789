#pragma once
#include <stdint.h>
struct Point {int32_t lat,lon; int16_t z; uint16_t gap;};
constexpr uint32_t LEGACY_TRACK=0x47505301;
struct Stats {uint32_t version=0x47505302,n=0,ms=0; float dist=0,up=0,down=0;};

// GPS UTC seconds since 1970. Zero represents missing time, including v1 points.
inline uint32_t gpsEpoch(unsigned y,unsigned m,unsigned d,unsigned h,unsigned min,unsigned sec){
 if(y<2000||y>2099||m<1||m>12||!d||h>23||min>59||sec>59)return 0;
 unsigned days[]={31,28+(y%4==0?1u:0u),31,30,31,30,31,31,30,31,30,31};
 if(d>days[m-1])return 0;
 unsigned n=10957+(y-2000)*365+(y-1997)/4+d-1;
 for(unsigned i=1;i<m;i++)n+=days[i-1];
 return ((n*24+h)*60+min)*60+sec;
}
struct TrackData {
 const Stats &stats;
 const Point *points;
 const uint32_t *utc;
};
