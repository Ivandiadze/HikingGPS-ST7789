#define STATUS_PREVIEW
#include "host.cpp"

void base(){
 setupCase(1); percent=-1; sky.gotGsv=true;
 sky.visible=12; int levels[]={12,42,37,29,44,35,48,20,39,12,30,0};
 for(int i=0;i<12;i++)sky.cn[i]=levels[i];
 path[0]=xy(-600,-600,400); path[1]=xy(-400,-350,450);
 path[2]=xy(-300,-420,510); path[3]=xy(-160,-200,480);
 path[4]=xy(-260,-130,550); path[5]=xy(-80,10,630);
 path[6]=xy(0,0,785); st.n=7;target=5;
 // Example coordinates, not a live location.
 pos.lat+=525200000;pos.lon+=134050000;
 for(unsigned i=0;i<st.n;i++){path[i].lat+=525200000;path[i].lon+=134050000;}
}
void previewCase(int n){
 base();
 switch(n){
 case 0: break;
 case 1: back=true; break;
 case 2: page=2;break;
 case 3: page=1;break;
 case 4: page=3;break;
 case 5: page=4;break;
 case 6: active=fixed=false;st.n=0;st.ms=0;sky.acquired=false;sky.used=0;now=28000;sky.lastNmea=now;sky.lastGsv=now;break;
 case 7: page=4;fixed=false;sky.used=0;volts=NAN;sky.gotGsv=false;break;
 case 8: active=false;break;
 case 9: active=false;st.n=0;st.ms=0;break;
 case 10: page=4;sky.mode=2;sky.hdop=2.3;sky.used=4;volts=3.45;break;
 case 11: menu=STOP;break;
 }
}
int main(){
 checks();
 FILE *file=fopen("status_frames.raw","wb");assert(file);
 uint8_t expected[7200];
 for(int n=0;n<12;n++){
  previewCase(n);draw();
  if(n==0)memcpy(expected,frame,sizeof frame);
  if(n>0&&n<=5){
   // GPS, battery and time must match pixel-for-pixel despite view change.
   for(int y=8;y<=48;y++)
    for(int x=8;x<232;x++){
     if(y<=24&&x<139)continue;
     int off=y*30+x/8,mask=128>>(x%8);
     assert((frame[off]&mask)==(expected[off]&mask));
    }
  }
  for(int y=0;y<240;y++)for(int x=0;x<240;x++)
   if(x<8||x>=232||y<8||y>=232)assert(!(frame[y*30+x/8]&(128>>(x%8))));
  lcd.row=nextRow=0;
  for(int j=0;j<30;j++)sendStripe();
  assert(lcd.row==240&&nextRow==240);
  assert(fwrite(frame,1,sizeof frame,file)==sizeof frame);
  uint8_t copy[7200]; memcpy(copy,frame,sizeof frame);
  memset(frame,255,sizeof frame);draw();assert(!memcmp(frame,copy,sizeof frame));
 }
 fclose(file);puts("Shared status, margins, stripe transfer and redraw OK");
}
