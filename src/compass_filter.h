#pragma once
#include <math.h>
#include <stdint.h>

struct CompassFilter {
 float angle=NAN, bias[3]={}, sum[3]={}, startG[3]={};
 uint32_t last=0, reference=0;
 int quiet=0;
 bool ready=false;

 void predict(uint32_t t, const float g[3], const float rate[3]){
  uint32_t dt=t-last;
  last=t;
  float n=g[0]*g[0]+g[1]*g[1]+g[2]*g[2];
  if(!ready){
   // Static offsets vary between modules. Check spread and gravity direction
   // over the entire window before accepting the measured zero rates.
   bool still=n>.64f && n<1.44f && dt<=80;
   for(int i=0;i<3;i++){
    if(!quiet) startG[i]=g[i];
    if(fabsf(rate[i])>20 || fabsf(g[i]-startG[i])>.04f ||
       (quiet && fabsf(rate[i]-sum[i]/quiet)>.65f)) still=false;
   }
   if(!still){quiet=0;return;}
   for(int i=0;i<3;i++) sum[i]=(quiet?sum[i]:0)+rate[i];
   if(++quiet==100){
    for(int i=0;i<3;i++) bias[i]=sum[i]/quiet;
    ready=true;
   }
   return;
  }
  float yz=g[1]*g[1]+g[2]*g[2];
  if(dt>80 || n<.64f || n>1.44f || yz<.10f*n || t-reference>500){
   angle=NAN;
   return;
  }
  for(int i=0;i<3;i++) if(fabsf(rate[i])>=249){angle=NAN;return;}
  // Forward, left, up. Clockwise heading is negative right-handed yaw.
  float yaw=-((rate[1]-bias[1])*g[1]+(rate[2]-bias[2])*g[2])*sqrtf(n)/yz;
  if(isfinite(angle)) angle=fmodf(angle+yaw*dt*.001f+360,360);
 }
 float correct(uint32_t t,float magnetic,bool useGyro){
  if(!useGyro || !ready){angle=NAN;return magnetic;}
  if(isfinite(magnetic)){
   uint32_t dt=t-reference;
   if(!isfinite(angle) || dt>500) angle=magnetic;
   else {
    float error=fmodf(magnetic-angle+540,360)-180;
    angle=fmodf(angle+error*dt/(600.f+dt)+360,360);
   }
   reference=t;
  } else if(t-reference>500) angle=NAN;
  return angle;
 }
};
