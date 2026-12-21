#pragma once
#include "config.h"
#include "compass_filter.h"

// The input is the selected native channel, before sign reversal.
inline float caseAccel(int i,float value){
 int j=abs(AXIS[i])-1;
 float a=(2*value-ACC_MAX[j]-ACC_MIN[j])/(ACC_MAX[j]-ACC_MIN[j]);
 return AXIS[i]<0?-a:a;
}
inline void caseField(const float native[3],float body[3]){
 for(int i=0;i<3;i++){
  int k=MAG_AXIS[i];
  body[i]=(k<0?-1:1)*native[abs(k)-1];
 }
}
inline CompassState tiltHeading(const float vertical[3],const float m[3],float &heading){
 heading=NAN;
 float n=hypotf(vertical[0],hypotf(vertical[1],vertical[2]));
 if(!CompassFilter::plausibleG(n))return CompassState::MOTION;
 float f=vertical[0]/n,l=vertical[1]/n,u=vertical[2]/n;
 if(fabsf(f)>.95f)return CompassState::TILT;
 // Horizontal forward and left have the same projection scale.
 float d=f*m[0]+l*m[1]+u*m[2];
 float x=m[0]-d*f,y=m[1]*u-m[2]*l;
 if(!isfinite(x)||!isfinite(y)||hypotf(x,y)<=.06f)return CompassState::FIELD;
 heading=fmodf(atan2f(y,x)*57.29577951f+DECLINATION+720.f,360.f);
 return CompassState::OK;
}
