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
 f.gravity[1]=1;f.gravity[2]=0;
 g[1]=1;g[2]=0;w[1]=90;
 f.predict(7120,g,w);
 assert(fabsf(f.angle-88.2f)<.01f);
 assert(isfinite(f.correct(7400,NAN,true)));
 assert(isnan(f.correct(8620,NAN,true)));
 assert(f.correct(8700,17,true)==17);
 assert(f.correct(8800,74,false)==74);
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
 CompassFilter inverted;
 float down[]={.085f,-.038f,-1.19f};
 for(unsigned t=20;t<=2000;t+=20){
  down[2]=(t/20%2)?-1.21f:-1.18f;
  inverted.predict(t,down,offset);
 }
 assert(inverted.ready && fabsf(inverted.restG-1.198f)<.005f);
 inverted.correct(2000,42,true);
 for(unsigned t=2020;t<=3020;t+=20){
  down[2]=(t/20%2)?-1.28f:-1.13f;
  inverted.predict(t,down,offset);
  assert(inverted.state==CompassState::OK && fabsf(inverted.angle-42)<.01f);
 }
 puts("Inverted sensor bias and acceleration jitter OK");
 CompassFilter noise;
 for(int i=1;i<=100;i++){
  float jitter[]={15.7f+(i%2?.9f:-.9f),-.7f,-2.5f};
  noise.predict(i*20,down,jitter);
 }
 assert(noise.ready && fabsf(noise.bias[0]-15.7f)<.01f);
 CompassFilter rotating;
 for(int i=1;i<=150;i++){
  float field[]={float(4*i),0,0};
  rotating.predict(i*20,down,offset);
  if(i%5==0)rotating.checkMotion(field);
 }
 assert(!rotating.ready);
 puts("Stationary jitter tolerated and slow magnetic rotation rejected");
 CompassFilter fast;
 fast.ready=true;
 float level[]={0,0,1},spin[]={0,0,-26200/CompassFilter::scale};
 fast.predict(20,level,spin);
 fast.correct(20,350,true);
 for(unsigned t=40;t<=220;t+=20)fast.predict(t,level,spin);
 assert(fabsf(fast.correct(220,NAN,true)-70)<.01f);
 float bump[]={1,0,1.3f},zero[]={0,0,0};
 fast.predict(240,bump,zero);
 assert(fast.state==CompassState::MOTION && isfinite(fast.angle));
 assert(fabsf(fast.gravity[0])<.001f);
 for(unsigned t=260;t<=1520;t+=20)fast.predict(t,level,zero);
 assert(isfinite(fast.correct(1520,NAN,true)));
 fast.predict(1540,level,zero);
 assert(isnan(fast.correct(1540,NAN,true)));
 fast.correct(1560,42,true);
 spin[2]=500;
 fast.predict(1580,level,spin);
 assert(fast.state==CompassState::LIMIT && !isfinite(fast.angle));
 float vertical[]={1,0,0};
 fast.predict(1600,vertical,zero);
 assert(fast.state==CompassState::TILT && !isfinite(fast.angle));
 fast.disconnect();
 assert(fast.state==CompassState::SENSOR && !fast.aligned);
 fast.predict(1620,level,zero);
 assert(fast.correct(1620,33,true)==33);
 fast.predict(1800,level,zero);
 assert(!isfinite(fast.angle));
 puts("500 dps, impact rejection, bounded gyro bridge, tilt and saturation OK");
 puts("MPU6050 bias, wrap, turns, roll, timeout and fallback OK");
}
