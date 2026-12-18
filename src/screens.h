#pragma once
#include "mono.h"
#include "sat_ui.h"
#include "trail_map.h"
#ifdef HOST_TEST
int percent=-1;
#else
constexpr int percent=-1; // No validated charge curve.
#endif
void battery(int x,int y,int r,int b){
 option(x,y,r-3,b,false);box(r-2,y+(b-y)/3,3,(b-y)/3);
 for(int i=0;i<4;i++)if(percent>=25*(i+1)-10){
  int w=(r-x-8)/4;
  box(x+4+i*w,y+4,w-2,b-y-7);
 }
}
const char *field_volts(){return isfinite(volts)&&volts>0?fmt("%.2f V",volts):"--";}
const char *field_battery(){return percent>=0?fmt("%d%%",percent):field_volts();}
const char *field_elev(){return isfinite(altitude)?fmt("%.0f m",altitude):"--";}
const char *field_asc(){return fmt("+%.0f m",st.up);}
const char *field_desc(){return fmt("-%.0f m",st.down);}
const char *field_elapsed(){return fmt("%02u:%02u",unsigned(st.ms/3600000),unsigned(st.ms/60000%60));}
const char *field_elapsed_full(){return fmt("%02u:%02u:%02u",unsigned(st.ms/3600000),unsigned(st.ms/60000%60),unsigned(st.ms/1000%60));}
int precisionKm(float m){return m>=999950?0:m>=99995?1:2;}
const char *field_kmValue(){return fmt("%.*f",precisionKm(st.dist),st.dist/1000);}
const char *field_trip(){return fmt("%.*f km",precisionKm(st.dist),st.dist/1000);}
bool validTarget(){return fixed&&st.n&&target>=0&&unsigned(target)<st.n;}
bool acrossGap(){return back&&validTarget()&&unsigned(target+1)<st.n&&path[target+1].gap;}
float homeMetres(){return fixed&&st.n?distanceM(pos,path[0]):NAN;}
float azimuth(){return validTarget()?bearing(pos,path[target]):NAN;}
float direction(){return wrap360(azimuth()-(isfinite(heading)?heading:0));}
const char *angleText(float a){return isfinite(a)?fmt("%03d~",int(roundf(wrap360(a)))%360):"--";}
const char *field_heading(){return angleText(heading);}
const char *field_next_bearing(){return angleText(azimuth());}
const char *field_compass_point(){
 static const char *names[]={"N","NE","E","SE","S","SW","W","NW"};
 return names[int((wrap360(heading)+22.5f)/45)%8];
}
const char *field_home(){
 float m=homeMetres();
 return m<1000?fmt("%.0f",m):fmt("%.*f",precisionKm(m),m/1000);
}
const char *field_unit(){return homeMetres()<1000?"m":"km";}
const char *field_gap_distance(){
 float m=distanceM(pos,path[target]);
 return m<1000?fmt("%.0f m",m):fmt("%.*f km",precisionKm(m),m/1000);
}
const char *field_zoom(){
 static const char *labels[]={"AUTO","50 m","200 m","500 m","1 km"};
 return labels[zoomLevel];
}
const char *field_mapState(){return acrossGap()?"GAP":back?"BACK":active?"REC":st.n==LIMIT?"FULL":"PAUSE";}
const char *field_footer(){
 if(flashErr)return "FLASH ERR";
 if(!back)return field_trip();
 if(!fixed)return "HOME --";
 float m=homeMetres();
 return m<1000?fmt("HOME %.0f m",m):fmt("HOME %.*f km",precisionKm(m),m/1000);
}
int zLow,zHigh;
bool profileRange(){
 zLow=32768;zHigh=-32768;
 for(unsigned i=0;i<st.n;i++){
  int z=path[i].z;
  if(z==INT16_MIN)continue;
  zLow=min(zLow,z);zHigh=max(zHigh,z);
 }
 if(zLow>zHigh)return false;
 int step=zHigh-zLow>=500?100:zHigh-zLow>=50?10:1;
 zLow=int(floorf(float(zLow)/step))*step;
 zHigh=int(ceilf(float(zHigh)/step))*step;
 if(zHigh==zLow){zLow--;zHigh++;}
 return true;
}
const char *field_top(){return fmt("%d",zHigh);}
const char *field_mid(){return fmt("%.0f",(zLow+zHigh)*.5);}
const char *field_bottom(){return fmt("%d",zLow);}
void profile(){
 line(54,66,54,157);line(54,157,225,157);
 for(int y:{66,111,157})line(50,y,54,y);
 int px=-1,py=0;
 for(unsigned i=0;i<st.n;i++){
  if(path[i].z==INT16_MIN){px=-1;continue;}
  int x=st.n==1?140:54+lroundf(171.f*i/(st.n-1));
  int y=157-lroundf(91.f*(path[i].z-zLow)/(zHigh-zLow));
  if(px>=0&&!path[i].gap){
   line(px,py,x,y,2);
   for(int a=px+1;a<=x;a++)if((a-54)%6==0)line(a,py+(y-py)*(a-px)/(x-px),a,157);
  }else disc(x,y,2);
  if(i==st.n-1)disc(x,y,3);
  px=x;py=y;
 }
}
#include "views.h"
void renderPage(){
 memset(frame,0,sizeof frame);
 if(calibrating)return view_calibrate();
 if(menu==STOP)return flashErr?view_save_failed():view_stop_save();
 if(menu==CONFIRM_DELETE)return flashErr?view_delete_failed():view_delete_cancel();
 if(menu==SAVED)return view_saved_return();
 if(arrived)return view_arrived();
 if(page==1)return isfinite(heading)?view_compass():view_no_compass();
 if(page==2){
  if(!st.n)return view_map_empty();
  if(zoomLevel&&!fixed)return view_map_wait();
  if(!zoomLevel&&!back&&!active&&fixed&&!flashErr)return view_trail();
  return view_zoom_auto();
 }
 if(page==3){
  if(!st.n)return view_profile_empty();
  return profileRange()?view_elevation():view_no_baro();
 }
 if(page==4)return view_gps_3d();
 if(!sky.acquired&&!active&&!back&&!st.n&&!flashErr)return view_search();
 if(flashErr&&!st.n&&!active&&!back)return view_fs_error();
 if(back){
  if(!validTarget())return active?view_return_wait():view_return_wait_paused();
  if(!active)return view_return_paused();
  if(acrossGap())return view_return_gap();
  return isfinite(heading)?view_return():view_north_up();
 }
 if(!active){
  if(!st.n)return fixed?view_ready():view_ready_lost();
  return st.n==LIMIT?view_full():view_paused();
 }
 if(!fixed)return view_rec_wait();
 if(percent>=0)return view_dashboard();
 return sky.gga()?view_rec_signal():view_recording();
}

void draw(){
 renderPage();
 // Keep a failed checkpoint visible even when the user changes pages.
 if(flashErr&&menu==NORMAL&&!(page==2&&st.n&&(!zoomLevel||fixed)&&!arrived&&!calibrating)){
  if(page||calibrating||arrived){
   box(8,8,224,42,false);
   textBox(8,8,231,49,21,100,1,"FLASH ERROR");
  }else{
   box(149,8,83,40,false);
   textBox(151,10,230,43,16,100,2,"FS ERR");
  }
 }
}
