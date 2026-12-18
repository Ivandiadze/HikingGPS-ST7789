#pragma once
bool dimension(int n){return sky.gotGsa&&sky.fresh(sky.lastGsa)&&sky.mode==n;}
const char *field_gps(){return fixed?"GPS FIX":"NO FIX";}
const char *field_gps_type(){return !fixed?"NO FIX":dimension(3)?"3D FIX":dimension(2)?"2D FIX":"FIX";}
const char *field_gps_signal(){return fixed&&sky.gga()?fmt("%02d",sky.used):"--";}
const char *field_sats(){return fixed&&sky.gga()?fmt("%d",sky.used):"--";}
const char *field_visible(){return sky.view()?fmt("%02d IN SKY",sky.visible):"-- IN SKY";}
const char *field_gps_used_visible(){
 char u[12]="--",v[12]="--";
 if(sky.gga())snprintf(u,sizeof u,"%02d",sky.used);
 if(sky.view())snprintf(v,sizeof v,"%02d",sky.visible);
 return fmt("%s / %s",u,v);
}
const char *field_gps_search(){
 if(!sky.received||now-sky.lastNmea>3000)return "NO NMEA";
 return fixed?fmt("FIX %d/3",sky.streak):"NO FIX";
}
const char *field_search_time(){
 unsigned s=(now-searchStart)/1000;
 return fmt("%02u:%02u:%02u",s/3600,s/60%60,s%60);
}
bool geometry(){return fixed&&sky.gga()&&sky.hdop>0;}
const char *field_hdop(){return geometry()?fmt("HDOP  %.1f",sky.hdop):"HDOP  --";}
const char *field_gps_alt(){
 return fixed&&sky.gga()&&isfinite(sky.gpsAlt)&&!dimension(2)?fmt("ALT  %.0f m",sky.gpsAlt):"ALT  --";
}
const char *field_lat(){return fixed?fmt("%.6f %c",fabs(pos.lat/1e7),pos.lat<0?'S':'N'):"--";}
const char *field_lon(){return fixed?fmt("%.6f %c",fabs(pos.lon/1e7),pos.lon<0?'W':'E'):"--";}
void quality(int x,int y,int r,int b){
 int level=!geometry()?0:sky.hdop<=1?4:sky.hdop<=1.5?3:sky.hdop<=2?2:1;
 int w=(r-x+1)/4;
 for(int i=0;i<4;i++){
  int h=i<level?(i+1)*(b-y+1)/4:1;
  box(x+i*w,b-h+1,w-1,h);
 }
}
void sat_bars(int x,int y,int r,int b){
 if(!sky.view()||!sky.visible){
  textBox(x,y,r,b,16,100,1,sky.view()?"NO SIGNAL":"NO GSV");return;
 }
 float step=float(r-x+1)/sky.visible;
 int w=min(21,int(step)-3);
 for(int i=0;i<sky.visible;i++){
  int h=constrain(int(lroundf(sky.cn[i]*(b-y+1)/50.f)),1,b-y+1);
  box(x+int(roundf((i+.5f)*step))-w/2,b-h+1,w,h);
 }
}
