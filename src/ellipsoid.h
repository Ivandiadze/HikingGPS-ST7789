#pragma once
#include <math.h>
#include <stdint.h>

// Native sensor axes. Apply the mounting transform after this correction.
struct MagCalibration {
 float center[3], matrix[3][3];
 uint32_t chip;
 void apply(const float raw[3],float out[3])const{
  for(int i=0;i<3;i++){
   out[i]=0;
   for(int j=0;j<3;j++)out[i]+=matrix[i][j]*(raw[j]-center[j]);
  }
 }
 bool valid()const{
  for(int i=0;i<3;i++){
   if(!isfinite(center[i]) || fabsf(center[i])>33000 || !(matrix[i][i]>0))return false;
   for(float v:matrix[i])if(!isfinite(v)||fabsf(v)>.02f)return false;
  }
  return chip!=0;
 }
};

struct EllipsoidFit {
 int16_t samples[300][3];
 int count=0;
 float rms=0;
 void add(const float raw[3]){
  if(count>=300)return;
  for(int j=0;j<3;j++)if(!isfinite(raw[j])||fabsf(raw[j])>32767)return;
  for(int j=0;j<3;j++)samples[count][j]=int16_t(raw[j]);
  count++;
 }

 // Pivoted elimination of a normalized least-squares system.
 template<int N> static bool solve(double (&a)[N][N+1]){
  for(int k=0;k<N;k++){
   int pivot=k;
   for(int i=k+1;i<N;i++)if(fabs(a[i][k])>fabs(a[pivot][k]))pivot=i;
   if(fabs(a[pivot][k])<1e-7)return false;
   for(int j=k;j<=N;j++){
    double x=a[pivot][j];a[pivot][j]=a[k][j];a[k][j]=x;
   }
   double div=a[k][k];
   for(int j=k;j<=N;j++)a[k][j]/=div;
   for(int i=0;i<N;i++)if(i!=k){
    double f=a[i][k];
    for(int j=k;j<=N;j++)a[i][j]-=f*a[k][j];
   }
  }
  return true;
 }

 // Jacobi diagonalization gives a symmetric square root without rotating north.
 static bool sqrtMatrix(double q[3][3],float out[3][3]){
  double v[3][3]={{1,0,0},{0,1,0},{0,0,1}};
  for(int it=0;it<32;it++){
   int p=0,r=1;
   for(int i=0;i<3;i++)for(int j=i+1;j<3;j++)
    if(fabs(q[i][j])>fabs(q[p][r])){p=i;r=j;}
   if(fabs(q[p][r])<1e-15)break;
   double a=.5*atan2(2*q[p][r],q[r][r]-q[p][p]),c=cos(a),s=sin(a);
   auto rotate=[&](double &x,double &y){double t=c*x-s*y;y=s*x+c*y;x=t;};
   for(int i=0;i<3;i++){rotate(q[i][p],q[i][r]);rotate(v[i][p],v[i][r]);}
   for(int i=0;i<3;i++)rotate(q[p][i],q[r][i]);
  }
  double low=q[0][0],high=low;
  for(int i=0;i<3;i++){
   low=fmin(low,q[i][i]);high=fmax(high,q[i][i]);
  }
  if(!(low>0) || high>16*low)return false;
  for(int i=0;i<3;i++)for(int j=0;j<3;j++){
   double value=0;
   for(int k=0;k<3;k++)value+=v[i][k]*sqrt(q[k][k])*v[j][k];
   out[i][j]=value;
  }
  return true;
 }

 const char* fit(uint8_t chip,MagCalibration &result){
  if(count<100)return "SAMPLES";
  double mid[3]={},span[3]={};
  for(int j=0;j<3;j++){
   int lo=32767,hi=-32768;
   for(int i=0;i<count;i++){
    int x=samples[i][j];
    if(x<lo)lo=x;
    if(x>hi)hi=x;
   }
   mid[j]=(hi+lo)*.5;span[j]=(hi-lo)*.5;
   if(span[j]<100)return "SPAN";
  }
  // x' Q x + 2 b' x = 1 in centered, scaled coordinates.
  double a[9][10]={};
  for(int i=0;i<count;i++){
   double x=(samples[i][0]-mid[0])/span[0],y=(samples[i][1]-mid[1])/span[1],
          z=(samples[i][2]-mid[2])/span[2];
   double d[]={x*x,y*y,z*z,2*x*y,2*x*z,2*y*z,2*x,2*y,2*z,1};
   for(int j=0;j<9;j++)for(int k=0;k<10;k++)a[j][k]+=d[j]*d[k];
  }
  if(!solve(a))return "RANK";
  double q[3][3]={{a[0][9],a[3][9],a[4][9]},
                  {a[3][9],a[1][9],a[5][9]},
                  {a[4][9],a[5][9],a[2][9]}};
  double center[3][4];
  for(int i=0;i<3;i++){
   for(int j=0;j<3;j++)center[i][j]=q[i][j];
   center[i][3]=-a[6+i][9];
  }
  if(!solve(center))return "CENTER";
  MagCalibration candidate={};candidate.chip=chip;
  double divisor=1;
  for(int i=0;i<3;i++){
   if(fabs(center[i][3])>.45)return "COVERAGE";
   divisor-=center[i][3]*a[6+i][9];
   candidate.center[i]=mid[i]+span[i]*center[i][3];
  }
  if(!(divisor>0))return "SHAPE";
  for(int i=0;i<3;i++)for(int j=0;j<3;j++)q[i][j]/=divisor*span[i]*span[j];
  if(!sqrtMatrix(q,candidate.matrix)||!candidate.valid())return "SHAPE";
  double err=0;
  int hits[6]={};
  for(int i=0;i<count;i++){
   float m[3],raw[3];
   for(int j=0;j<3;j++)raw[j]=samples[i][j];
   candidate.apply(raw,m);
   float norm=sqrtf(m[0]*m[0]+m[1]*m[1]+m[2]*m[2]);
   if(fabsf(norm-1)>.38f)return "OUTLIER";
   err+=(norm-1)*(norm-1);
   for(int j=0;j<3;j++)if(fabsf(m[j])>.73f*norm)hits[2*j+(m[j]>0)]++;
  }
  rms=sqrt(err/count);
  for(int n:hits)if(n<3)return "COVERAGE";
  if(!(rms<.10f))return "NOISE";
  result=candidate;
  return "OK";
 }
};
