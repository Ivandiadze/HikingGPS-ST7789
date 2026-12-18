struct Button {
 int pin;bool raw=false,down=false,held=false;
 uint32_t changed=0,pressed=0;
 Button(int p):pin(p){}
 int event(bool hold){
  bool r=!digitalRead(pin);
  if(raw!=r){raw=r;changed=now;}
  if(raw!=down && now-changed>=DEBOUNCE){
   down=raw;
   if(down){pressed=now;held=false;}
   else if(!held)return 1;
  }
  if(hold && down && !held && now-pressed>=HOLD){held=true;return 2;}
  return 0;
 }
} modeKey(MODE_PIN),actionKey(ACTION_PIN);
bool pending,loadedSaved;
uint8_t zoomLevel=0;
uint32_t clicked;

enum Menu { NORMAL, STOP, CONFIRM_DELETE, SAVED };
Menu menu=NORMAL;
bool resumeAfterCancel;
uint32_t menuTime;
void openMenu(Menu next){
 menu=next;discard=false;pending=false;menuTime=now;
}
void leaveReturn(){
 active=back=arrived=false;
 if(loadedSaved)st=Stats{};
 loadedSaved=false;page=0;resetLeg();
}
void startReturn(){
 resetLeg();page=0;back=active=true;target=st.n-1;
}
void handle(int m,int a){
 if(calibrating)return;
 if(a==2){
  if(page==2 && menu==NORMAL && !arrived){
   pending=false;zoomLevel=fixed?(zoomLevel+1)%5:0;
  }
  return;
 }
 if(menu!=NORMAL){
  if(m==2){
   if(menu==CONFIRM_DELETE)openMenu(STOP);
   else if(menu==STOP){openMenu(NORMAL);active=resumeAfterCancel;resetLeg();}
   return;
  }
  if(m==1)discard=!discard;
  if(!a || now-menuTime<=DOUBLE_MS)return;
  if(menu==SAVED){
   bool newTrack=discard;
   openMenu(NORMAL);
   if(newTrack)st=Stats{};
   else{loadedSaved=true;startReturn();}
  }else if(menu==STOP){
   if(discard)openMenu(CONFIRM_DELETE);
   else if(finish(false))openMenu(SAVED);
  }else if(!discard)openMenu(STOP);
  else if(finish(true)){st=Stats{};openMenu(NORMAL);}
  return;
 }
 if(m==1 && !arrived)page=(page+1)%5;
 if(m==2){
  pending=false;active=arrived=false;resetLeg();page=0;
  if(back)leaveReturn();
  else{
   checkpoint();
   if(!st.n){flashErr=!loadTrack(saved);loadedSaved=st.n>0;}
   if(st.n)startReturn();
  }
  return;
 }
 if(pending && now-clicked>DOUBLE_MS){
  pending=false;resetLeg();page=0;
  if(!arrived && (back || st.n<LIMIT))active=!active;
  if(!active)checkpoint();
 }
 if(a){
  if(!pending){pending=true;clicked=now;}
  else{
   pending=false;resumeAfterCancel=active;active=false;resetLeg();page=0;
   if(back)leaveReturn();
   else if(st.n){checkpoint();openMenu(STOP);}
  }
 }
}
void buttons(){int m=modeKey.event(true),a=actionKey.event(page==2 && menu==NORMAL);handle(m,a);}
