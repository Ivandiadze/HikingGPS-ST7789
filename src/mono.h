#pragma once
#include "roboto.h"
uint8_t frame[240*30];
int clipTop=8,clipBottom=231;
void pixel(int x,int y,bool white=true){
 if(x<8||x>231||y<clipTop||y>clipBottom)return;
 uint8_t &b=frame[y*30+x/8],m=128>>(x%8);
 if(white)b|=m;else b&=~m;
}
void box(int x,int y,int w,int h,bool white=true){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)pixel(x+i,y+j,white);
}
void line(int x,int y,int u,int v,int thick=1){
 int dx=abs(u-x),dy=-abs(v-y),sx=x<u?1:-1,sy=y<v?1:-1,e=dx+dy;
 for(;;){
  box(x,y,thick,thick);
  if(x==u&&y==v)break;
  int p=2*e;
  if(p>=dy){e+=dy;x+=sx;}
  if(p<=dx){e+=dx;y+=sy;}
 }
}
void disc(int x,int y,int r,bool white=true){
 for(int i=-r;i<=r;i++){
  int w=int(sqrtf(r*r-i*i));
  box(x-w,y+i,2*w+1,1,white);
 }
}
void option(int x,int y,int r,int b,bool chosen){
 box(x+2,y,r-x-3,b-y+1);box(x,y+2,r-x+1,b-y-3);
 if(!chosen)box(x+2,y+2,r-x-3,b-y-3,false);
}
void bitmap(int x,int y,int w,int h,unsigned off){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)
  if(ink[off+j*((w+7)/8)+i/8]&(128>>(i%8)))pixel(x+i,y+j);
}
// Use visible glyph bounds, including punctuation and negative bearings.
void textBox(int x,int y,int r,int b,int size,int sx,int align,const char *s,bool inverse=false){
 const Glyph *font=fontAt(size);
 int l=9999,t=l,right=-9999,bottom=right,pen=0;
 for(auto p=s;*p;p++){
  const Glyph &g=font[*p-32];
  if(g.w){
   int a=(pen+8)/16+g.x;
   l=min(l,a);right=max(right,a+g.w);t=min(t,int(g.y));bottom=max(bottom,g.y+g.h);
  }
  pen+=g.advance;
 }
 int w=right-l,h=bottom-t;
 if(w<=0||h<=0)return;
 int W=min(r-x+1,(w*sx+50)/100),H=min(b-y+1,h);
 if(W*125<w*sx)H=min(H,max(1,h*W*125/(w*sx)));
 x+=(r-x+1-W)*align/2;y+=(b-y+1-H)/2;
 pen=0;
 for(auto p=s;*p;p++){
  const Glyph &g=font[*p-32];
  int a=(pen+8)/16+g.x-l;
  pen+=g.advance;
  if(!g.w)continue;
  for(int j=0;j<H;j++){
   int v=(j*h+h/2)/H+t-g.y;
   if(v<0||v>=g.h)continue;
   for(int i=max(0,a*W/w);i<W;i++){
    int u=(i*w+w/2)/W-a;
    if(u>=g.w)break;
    if(u>=0&&(ink[g.offset+v*((g.w+7)/8)+u/8]&(128>>(u%8))))pixel(x+i,y+j,!inverse);
   }
  }
 }
}
const char *fmt(const char *pattern,...){
 static char buf[64];va_list ap;va_start(ap,pattern);
 vsnprintf(buf,sizeof buf,pattern,ap);va_end(ap);return buf;
}
float wrap360(float a){return fmodf(fmodf(a,360)+360,360);}
// Fit the rotated polygon, keeping its aspect ratio even on diagonals.
void pointerBox(int l,int t,int r,int b,float deg){
 float a=radians(deg),s=sinf(a),c=cosf(a);
 float x[]={0,38,0,-38},y[]={-54,41,23,41};
 float left=100,right=-100,top=100,bottom=-100;
 for(int k=0;k<4;k++){
  float u=x[k]*c-y[k]*s,v=x[k]*s+y[k]*c;
  x[k]=u;y[k]=v;
  left=min(left,u);right=max(right,u);top=min(top,v);bottom=max(bottom,v);
 }
 float scale=min((r-l)/(right-left),(b-t)/(bottom-top));
 int X[4],Y[4];
 for(int k=0;k<4;k++){
  X[k]=roundf((l+r+(2*x[k]-left-right)*scale)/2);
  Y[k]=roundf((t+b+(2*y[k]-top-bottom)*scale)/2);
 }
 auto side=[&](int i,int j,int u,int v){
  return (X[j]-X[i])*(v-Y[i])-(Y[j]-Y[i])*(u-X[i]);
 };
 for(int k:{1,3}){
  for(int v=t;v<=b;v++)for(int u=l;u<=r;u++){
   int e=side(0,k,u,v),f=side(k,2,u,v),g=side(2,0,u,v);
   if((e>=0&&f>=0&&g>=0)||(e<=0&&f<=0&&g<=0))pixel(u,v);
  }
  line(X[0],Y[0],X[k],Y[k]);line(X[2],Y[2],X[k],Y[k]);
 }
}
void rose(){
 disc(80,142,72);disc(80,142,70,false);
 for(int d=0;d<360;d+=10){
  float x=sinf(radians(d)),y=-cosf(radians(d));
  int k=d%90?66:62;
  line(80+roundf(x*k),142+roundf(y*k),80+roundf(x*71),142+roundf(y*71),d%90?1:2);
 }
}

// Screen up is the top of the case. North rotates opposite to device yaw.
void compassNeedle(float course){
 float a=radians(-course),nx=sinf(a),ny=-cosf(a);
 // Project each pixel into the needle frame. The north blade is solid,
 // the south blade has an open center and a flat end.
 for(int y=-41;y<=41;y++)for(int x=-41;x<=41;x++){
  float along=x*nx+y*ny,across=fabsf(x*ny-y*nx);
  if(along>=0){
   if(along<=41 && across<=.55f+10*(41-along)/41)pixel(80+x,142+y);
  }else if(along>=-37){
   float width=10.5f+along*.18f;
   if(across<=width && (across>=width-2.5f || along<=-34))pixel(80+x,142+y);
  }
 }
 disc(80,142,8,false);
 disc(80,142,6);
 disc(80,142,3,false);
 disc(80,142,1);
}
void compassDial(float course){
 rose();
 float a=radians(-course),x=sinf(a),y=-cosf(a);
 // Keep the letters upright and aligned with the two ends of the needle.
 for(const char* label:{"N","E","S","W"}){
  int cx=80+roundf(52*x),cy=142+roundf(52*y);
  textBox(cx-8,cy-7,cx+8,cy+7,17,100,1,label);
  float old=x;x=-y;y=old;
 }
 compassNeedle(course);
}
