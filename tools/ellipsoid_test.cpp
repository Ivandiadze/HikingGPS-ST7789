#include "../src/ellipsoid.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(){
 EllipsoidFit fit={};
 MagCalibration cal={};
 float source[300][3];
 for(int i=0;i<300;i++){
  float z=(i+.5f)/150-1,r=sqrtf(1-z*z),x=r*cosf(i*2.4f),y=r*sinf(i*2.4f);
  source[i][0]=x;source[i][1]=y;source[i][2]=z;
  float raw[]={-420+950*x+160*y-60*z,180+160*x+680*y+90*z,2120-60*x+90*y+840*z};
  fit.add(raw);
 }
 assert(!strcmp(fit.fit(44,cal),"OK") && cal.valid() && fit.rms<.005);
 for(int i=0;i<300;i++){
  float p[3],v[3];
  for(int j=0;j<3;j++)p[j]=fit.samples[i][j];
  cal.apply(p,v);
  for(int j=0;j<3;j++)assert(fabsf(v[j]-source[i][j])<.005f);
 }
 MagCalibration old=cal;
 fit.samples[5][0]=18000;
 assert(strcmp(fit.fit(44,cal),"OK"));
 fit.count=0;
 assert(strcmp(fit.fit(44,cal),"OK"));
 for(int i=0;i<200;i++){
  float x=800*cosf(i*.1f),y=800*sinf(i*.1f);
  float planar[]={x,y,.5f*x+y};
  fit.add(planar);
 }
 assert(strcmp(fit.fit(44,cal),"OK") && !memcmp(&old,&cal,sizeof cal));
 puts("Ellipsoid cross-axis recovery, planar data, outliers and rollback OK");
}
