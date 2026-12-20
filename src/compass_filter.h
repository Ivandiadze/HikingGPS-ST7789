#pragma once
#include <math.h>
#include <stdint.h>

enum class CompassState { OK, WAIT, SENSOR, CAL, TILT, MOTION, FIELD, LIMIT, GAP };
inline const char* compassReason(CompassState s){
 switch(s){
  case CompassState::OK:return "OK";
  case CompassState::SENSOR:return "SENSOR";
  case CompassState::CAL:return "CAL";
  case CompassState::TILT:return "TILT";
  case CompassState::MOTION:return "MOTION";
  case CompassState::FIELD:return "FIELD";
  case CompassState::LIMIT:return "LIMIT";
  case CompassState::GAP:return "GAP";
  default:return "WAIT";
 }
}
struct CompassFilter {
 static constexpr uint32_t bridgeMs=1500;
 static constexpr float scale=65.5f;
 float gravity[3]={};
 float restG=1, sumG=0;
 float varianceSum[3]={},firstField[3]={};
 bool haveField=false;
 void checkMotion(const float m[3]){
  if(ready || !quiet)return;
  if(!haveField){
   for(int i=0;i<3;i++)firstField[i]=m[i];
   haveField=true;return;
  }
  float drift=0;
  for(int i=0;i<3;i++)drift+=(m[i]-firstField[i])*(m[i]-firstField[i]);
  if(drift>100*100)quiet=0;
 }
 // An offset accelerometer can read 0.86 g face up and 1.19 g face down.
 // Estimate the local resting magnitude separately from the unit vector.
 static bool plausibleG(float norm){return norm>=.72f && norm<=1.32f;}
 bool aligned=false;
 CompassState state=CompassState::WAIT;
 void disconnect(){
  aligned=false;angle=NAN;quiet=0;state=CompassState::SENSOR;
 }
 // Propagate the vertical in body coordinates, then slowly correct it
 // with normalized acceleration. Ignore impacts and downweight lateral shocks.
 void trackVertical(const float a[3],const float w[3],float n,float seconds,bool plausible){
  if(!aligned){
   if(!plausible)return;
   for(int i=0;i<3;i++) gravity[i]=a[i]/sqrtf(n);
   aligned=true;
   return;
  }
  float d[3],v[3],length=0;
  for(int i=0;i<3;i++) d[i]=ready?(w[i]-bias[i])*seconds*.017453293f:0;
  for(int i=0;i<3;i++){
   int j=(i+1)%3,k=(i+2)%3;
   v[i]=gravity[i]+gravity[j]*d[k]-gravity[k]*d[j];
   length+=v[i]*v[i];
  }
  float dot=0;
  for(int i=0;i<3;i++){v[i]/=sqrtf(length);dot+=v[i]*a[i];}
  float weight=seconds/((ready?.24f:.06f)+seconds);
  if(ready && dot<.96f*sqrtf(n)) weight*=.20f;
  length=0;
  for(int i=0;i<3;i++){
   gravity[i]=plausible?v[i]+weight*(a[i]/sqrtf(n)-v[i]):v[i];
   length+=gravity[i]*gravity[i];
  }
  if(length<.01f){aligned=false;return;}
  for(float &x:gravity)x/=sqrtf(length);
 }

 float angle=NAN, bias[3]={}, sum[3]={}, startG[3]={};
 uint32_t last=0, reference=0;
 int quiet=0;
 bool ready=false;

 void predict(uint32_t t, const float g[3], const float rate[3]){
  uint32_t dt=t-last;
  last=t;
  float n=g[0]*g[0]+g[1]*g[1]+g[2]*g[2];
  if(dt>80){aligned=false;angle=NAN;}
  state=dt>80?CompassState::GAP:CompassState::OK;
  for(int i=0;i<3;i++) if(fabsf(rate[i])>=499){
   disconnect();state=CompassState::LIMIT;return;
  }
  float norm=sqrtf(n);
  bool valid=plausibleG(norm);
  if(ready && valid){
   // Track gradual attitude changes, reject short spikes relative to rest.
   restG+=(norm-restG)*dt/(1200.f+dt);
   valid=fabsf(norm-restG)<.20f;
  }
  trackVertical(g,rate,n,dt*.001f,valid);
  if(!aligned || !valid) state=CompassState::MOTION;
  if(aligned && fabsf(gravity[0])>.95f) state=CompassState::TILT;
  if(!ready){
   // Reject clear movement immediately. Use window variance for jitter
   // instead of resetting on a single moderately noisy gyro sample.
   if(!quiet)haveField=false;
   for(int i=0;i<3;i++){
    if(!quiet){startG[i]=g[i];sum[i]=varianceSum[i]=0;}
    if(!valid || dt>80 || fabsf(rate[i])>22 || fabsf(g[i]-startG[i])>.075f ||
       (quiet && fabsf(rate[i]-sum[i]/quiet)>5.f)){
     quiet=0;return;
    }
    float delta=rate[i]-(quiet?sum[i]/quiet:0);
    sum[i]+=rate[i];
    varianceSum[i]+=delta*(rate[i]-sum[i]/(quiet+1));
   }
   sumG=(quiet?sumG:0)+norm;
   if(++quiet==100){
    for(int i=0;i<3;i++)if(varianceSum[i]>quiet*1.6f*1.6f){quiet=0;return;}
    restG=sumG/quiet;
    for(int i=0;i<3;i++) bias[i]=sum[i]/quiet;
    ready=true;
   }
   return;
  }
  if(!aligned || state==CompassState::TILT || t-reference>bridgeMs){
   angle=NAN;return;
  }
  float y=gravity[1],z=gravity[2];
  // Forward, left, up. Clockwise heading is negative right-handed yaw.
  float yaw=-((rate[1]-bias[1])*y+(rate[2]-bias[2])*z)/(y*y+z*z);
  if(isfinite(angle)) angle=fmodf(angle+yaw*dt*.001f+360,360);
 }
 float correct(uint32_t t,float magnetic,bool useGyro){
  if(!useGyro || !ready){angle=NAN;return magnetic;}
  if(isfinite(magnetic)){
   uint32_t dt=t-reference;
   if(!isfinite(angle) || dt>bridgeMs) angle=magnetic;
   else {
    float error=fmodf(magnetic-angle+540,360)-180;
    angle=fmodf(angle+error*dt/(600.f+dt)+360,360);
   }
   reference=t;
  } else if(t-reference>bridgeMs) angle=NAN;
  return angle;
 }
};
