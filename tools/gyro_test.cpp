#include "../src/compass_filter.h"
#include <assert.h>
#include <stdio.h>
int main(){
 CompassFilter f;
 float g[]={0,0,1}, w[]={0,0,28};
 for(unsigned t=20;t<=2000;t+=20) f.predict(t,g,w);
 assert(!f.ready && f.correct(2000,359,true)==359);
 w[2]=1;
 for(unsigned t=2020;t<=4000;t+=20) f.predict(t,g,w);
 assert(f.ready && f.correct(4000,359,true)==359);
 for(unsigned t=4020;t<=6000;t+=20){
  f.predict(t,g,w);
  if(t%100==0) assert(f.correct(t,359,true)==359);
 }
 float h=f.correct(6100,1,true);
 assert(h>359 && h<360);
 f.predict(6100,g,w);
 assert(f.correct(6100,0,true)==0);
 w[2]=-89;
 for(unsigned t=6120;t<=7100;t+=20){
  f.predict(t,g,w);
  if(t%100==0) f.correct(t,(t-6100)*.09f,true);
 }
 assert(fabsf(f.angle-90)<.01f);
 g[1]=1;g[2]=0;w[1]=90;
 f.predict(7120,g,w);
 assert(fabsf(f.angle-88.2f)<.01f);
 assert(isfinite(f.correct(7400,NAN,true)));
 assert(isnan(f.correct(7620,NAN,true)));
 assert(f.correct(7700,17,true)==17);
 assert(f.correct(7800,74,false)==74);
 assert(isnan(f.angle));
 CompassFilter bench;
 float measured[]={.01f,0,.86f}, offset[]={15.27f,-.73f,-2.60f};
 for(unsigned t=20;t<=2000;t+=20){
  measured[0]=(t/20%2)?.1f:0;
  bench.predict(t,measured,offset);
 }
 assert(!bench.ready);
 measured[0]=.01f;
 for(unsigned t=2020;t<=4200;t+=20) bench.predict(t,measured,offset);
 assert(bench.ready && fabsf(bench.bias[0]-15.27f)<.001f);
 bench.correct(4200,45,true);
 for(unsigned t=4220;t<=4600;t+=20) bench.predict(t,measured,offset);
 assert(fabsf(bench.angle-45)<.001f);
 puts("MPU6050 bias, wrap, turns, roll, timeout and fallback OK");
}
