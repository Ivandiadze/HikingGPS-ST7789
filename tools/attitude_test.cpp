#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "../src/attitude.h"
int main(){
 const float rad=.01745329252f;
 float h,worst=0;
 int count=0;
 for(int p=-45;p<=45;p+=15)for(int r=-45;r<=45;r+=15)
 for(int a=0;a<360;a+=5){
  float sp=sinf(p*rad),cp=cosf(p*rad),sr=sinf(r*rad),cr=cosf(r*rad);
  float up[]={sp,cp*sr,cp*cr},forward[]={cp,-sp*sr,-sp*cr},left[]={0,cr,-sr};
  float b[3],g[3],m[3];
  for(int i=0;i<3;i++)
   b[i]=.4f*(cosf(a*rad)*forward[i]+sinf(a*rad)*left[i])-.9165f*up[i];
  float native[]={b[1],b[0],-b[2]};
  caseField(native,m);
  float raw[]={.044895f+1.007845f*up[0],-.017165f-1.010375f*up[1],-.17685f-1.02168f*up[2]};
  for(int i=0;i<3;i++)g[i]=caseAccel(i,raw[abs(AXIS[i])-1]);
  assert(tiltHeading(g,m,h)==CompassState::OK);
  float error=fabsf(remainderf(h-a,360));
  assert(error<.01f);
  worst=fmaxf(worst,error);
  ++count;
 }
 float pole[]={1,0,0},flat[]={0,0,1};
 assert(tiltHeading(pole,flat,h)==CompassState::TILT && isnan(h));
 assert(tiltHeading(flat,flat,h)==CompassState::FIELD && isnan(h));
 printf("%d synthetic orientations, max error %.6f degrees\n",count,worst);
}
