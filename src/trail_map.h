#pragma once
namespace trail {
struct XY {float x,y;};
float scale,bar;
bool cut(float p,float q,float &a,float &b){
 if(p==0)return q>=0;
 float t=q/p;
 if(p<0)a=max(a,t);else b=min(b,t);
 return a<=b;
}
void segment(XY p,XY q,bool dashed,int &phase){
 float a=0,b=1,dx=q.x-p.x,dy=q.y-p.y;
 if(!cut(-dx,p.x-8,a,b)||!cut(dx,231-p.x,a,b)||
    !cut(-dy,p.y-clipTop,a,b)||!cut(dy,clipBottom-p.y,a,b))return;
 int x=lroundf(p.x+a*dx),y=lroundf(p.y+a*dy);
 int u=lroundf(p.x+b*dx),v=lroundf(p.y+b*dy);
 if(!dashed){line(x,y,u,v,2);return;}
 int n=max(abs(u-x),abs(v-y));
 for(int i=0;i<n;i++,phase++)
  if(phase%9<5)box(x+(u-x)*i/n,y+(v-y)*i/n,2,2);
}
bool visible(XY p){return p.x>=13&&p.x<=226&&p.y>=clipTop+5&&p.y<=clipBottom-5;}
void draw(bool overview){
 const int widths[]={0,50,200,500,1000};
 int width=widths[zoomLevel];
 clipTop=overview?59:80;clipBottom=overview?230:189;
 Point origin=width?pos:path[0];
 float factor=.0111195f,lonScale=factor*cos(radians(origin.lat/1e7));
 auto metres=[&](Point p)->XY{
  int64_t d=int64_t(p.lon)-origin.lon;
  if(d>1800000000LL)d-=3600000000LL;
  if(d< -1800000000LL)d+=3600000000LL;
  return {d*lonScale,float(int64_t(origin.lat)-p.lat)*factor};
 };
 XY center={0,0};scale=223.f/max(width,1);
 if(!width){
  XY lo={0,0},hi=lo;
  for(unsigned i=0;i<st.n+(fixed?1:0);i++){
   XY p=metres(i==st.n?pos:path[i]);
   lo.x=min(lo.x,p.x);hi.x=max(hi.x,p.x);lo.y=min(lo.y,p.y);hi.y=max(hi.y,p.y);
  }
  center={(lo.x+hi.x)/2,(lo.y+hi.y)/2};
  scale=min(223.f/50,min((overview?202.f:201.f)/max(1.f,hi.x-lo.x),(overview?144.f:87.f)/max(1.f,hi.y-lo.y)));
 }
 auto screenXY=[&](Point p)->XY{
  XY m=metres(p);return {(overview?125.f:119.5f)+(m.x-center.x)*scale,(overview?143.f:134.5f)+(m.y-center.y)*scale};
 };
 int phase=0;
 XY first=screenXY(path[0]),last=first;
 for(unsigned i=1;i<st.n;i++){
  XY next=screenXY(path[i]);
  if(!path[i].gap){
   // Identical projected pixels add no detail. Keep every endpoint in storage.
   if(fabsf(last.x-next.x)>=1||fabsf(last.y-next.y)>=1||roundf(last.x)!=roundf(next.x)||roundf(last.y)!=roundf(next.y))
    segment(last,next,back&&int(i)>target,phase);
  }
  else if(visible(last)){disc(round(last.x),round(last.y),4);disc(round(last.x),round(last.y),2,false);}
  if(overview&&visible(next))disc(round(next.x),round(next.y),3);
  last=next;
 }
 if(visible(first)){
  int x=round(first.x),y=round(first.y);
  box(x-5,y-5,11,11);box(x-3,y-3,7,7,false);
  if(overview){
   int l=x<170?x+12:x-62;
   textBox(l,y-8,l+50,y+8,14,100,0,"START");
  }
 }
 if(visible(last)&&st.n>1){
  int x=round(last.x),y=round(last.y);
  line(x,y,x,y-11,2);
  for(int j=0;j<7;j++)box(x,y-11+j,8-2*abs(j-3),1);
 }
 if(fixed){
  XY here=screenXY(pos);int x=round(here.x),y=round(here.y);
  disc(x,y,11,false);
  if(isfinite(heading)){
   float a=radians(heading),s=sinf(a),c=cosf(a);
   for(int sign:{-1,1}){
    int u=x+round(sign*9*c-8*s),v=y+round(sign*9*s+8*c);
    line(x+round(11*s),y-round(11*c),u,v,2);
    line(u,v,x-round(5*s),y+round(5*c),2);
   }
  }else{disc(x,y,7);disc(x,y,5,false);disc(x,y,2);}
 }
 clipTop=8;clipBottom=231;
 if(width)bar=width/(width==200?10.f:5.f);
 else{
  float budget=(overview?74:48)/scale;
  bar=1;while(bar*10<=budget)bar*=10;
  if(bar*5<=budget)bar*=5;else if(bar*2<=budget)bar*=2;
 }
}
}
void ruler(int right,int y,int tick){
 int len=lroundf(trail::bar*trail::scale);
 if(y==224)right=190+len/2;
 box(right-len,y,len+1,2);
 for(int x:{right-len,right})box(x,y-tick,2,2*tick+2);
}
const char *field_scale(){
 return trail::bar>=1000?fmt("%.0f km",trail::bar/1000):fmt("%.0f m",trail::bar);
}
