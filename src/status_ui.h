#pragma once
// Shared status UI: 2 px icon strokes, 8 px safe margin, no extra framebuffer.
void clockIcon(int cx,int cy,int r=8){
 disc(cx,cy,r);
 disc(cx,cy,r-2,false);
 line(cx,cy,cx,cy-r+3,2);
 line(cx,cy,cx+r-4,cy+2,2);
}
void mountainIcon(int x,int y){
 line(x,y+15,x+8,y+3,2);
 line(x+8,y+3,x+14,y+11,2);
 line(x+14,y+11,x+20,y+4,2);
 line(x+20,y+4,x+26,y+15,2);
 line(x,y+15,x+26,y+15,2);
}
void batteryIcon(int x,int y){
 // When the charge curve is unknown, show +/- rather than an empty battery.
 box(x,y,24,14);
 box(x+2,y+2,20,10,false);
 box(x+24,y+4,3,6);
 if(percent>=0){
  int w=constrain(percent,0,100)*18/100;
  if(w)box(x+3,y+3,w,8);
 }else{
  box(x+5,y+6,5,2);
  box(x+14,y+6,6,2);
  box(x+16,y+4,2,6);
 }
}
void satelliteIcon(int x,int y){
 // Compact dish with a base. No fixed-looking bars for an unknown fix.
 line(x+1,y+2,x+10,y+11,2);
 line(x+1,y+2,x+1,y+7,2);
 line(x+1,y+7,x+5,y+11,2);
 line(x+5,y+11,x+10,y+11,2);
 line(x+6,y+7,x+12,y+1,2);
 disc(x+12,y+1,2);
 line(x+6,y+12,x+6,y+15,2);
 box(x+2,y+15,10,2);
}
const char* statusGps(){
 if(!fixed)return "NO FIX";
 const char *type=dimension(3)?"3D":dimension(2)?"2D":"FIX";
 return sky.gga()?fmt("%s %02d",type,sky.used):fmt("%s --",type);
}
void playIcon(int x,int y,int w,int h){
 for(int i=0;i<h;i++){
  int span=1+(w-1)*(h-1-abs(2*i-(h-1)))/(h-1);
  box(x,y+i,span,1);
 }
}
void northIcon(int cx,int y,int h){
 line(cx,y,cx,y+h-1,2);
 line(cx,y,cx-4,y+5,2);
 line(cx,y,cx+4,y+5,2);
}
void statusTitle(const char *title){
 box(8,8,130,17,false);
 if(!strcmp(title,"REC")){disc(13,16,4);textBox(24,8,137,24,18,100,0,title);}
 else textBox(8,8,137,24,18,100,0,title);
}
void statusHeader(const char *title){
 // The two rows keep every status item in the same position on every view.
 statusTitle(title);
 batteryIcon(143,9);
 textBox(175,8,231,24,16,100,2,field_battery());
 satelliteIcon(10,30);
 textBox(31,28,102,47,16,100,0,statusGps());
 quality(106,31,126,45);
 box(135,29,1,17);
 clockIcon(151,37,8);
 textBox(165,28,231,47,17,100,2,field_elapsed());
 box(8,51,224,2);
}
