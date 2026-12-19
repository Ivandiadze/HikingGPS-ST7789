#pragma once
// GP talker, one epoch at a time. Never combine fragments from different GSV cycles.
struct Sky {
 char line[100]={};
 int n=0,mode=0,used=0,visible=0,total=0,next=0,count=0;
 uint8_t cn[36]={},stage[36]={};
 float hdop=0,gpsAlt=NAN;
 uint32_t lastGsa=0,lastGsv=0,lastGga=0,began=0,lastNmea=0;
 bool gotGsa=false,gotGsv=false,gotGga=false,received=false;
 int streak=0;
 bool acquired=false;
 bool fresh(uint32_t time)const{return now-time<5500;}
 bool view()const{return gotGsv && fresh(lastGsv);}
 bool gga()const{return gotGga && now-lastGga<3000;}
 void feed(char c){
  if(c=='$'){n=0;line[n++]=c;return;}
  if(!n)return;
  if(c!='\r'&&c!='\n'){
   if(n<99)line[n++]=c;else n=0;
   return;
  }
  line[n]=0;n=0;
  char *end=strchr(line,'*');
  if(!end||strlen(end+1)!=2||!isxdigit(end[1])||!isxdigit(end[2]))return;
  uint8_t sum=0;
  for(char *p=line+1;p<end;p++)sum^=*p;
  if(sum!=strtol(end+1,nullptr,16))return;
  *end=0;
  // Preserve every empty field, including a missing final GSV C/N0.
  // Never add a null token to the field array on embedded libc.
  char* fields[24]={line+1};int size=1;
  for(char* p=line+1;*p;p++){
   if(*p!=',')continue;
   if(size>=24)return;
   *p=0;
   fields[size++]=p+1;
  }
  if(strncmp(fields[0],"GP",2))return;
  received=true;lastNmea=now;
  if(!strcmp(fields[0],"GPGGA")&&size>=11){
   used=constrain(atoi(fields[7]),0,99);hdop=atof(fields[8]);
   gpsAlt=atoi(fields[6]) && *fields[9] && !strcmp(fields[10],"M")?atof(fields[9]):NAN;
   gotGga=true;lastGga=now;
  }else if(!strcmp(fields[0],"GPGSA")&&size>=3){
   mode=atoi(fields[2]);lastGsa=now;gotGsa=true;
  }else if(!strcmp(fields[0],"GPGSV")&&size>=4){
   int pages=atoi(fields[1]),part=atoi(fields[2]),sv=atoi(fields[3]);
   if(part==1){next=1;total=pages;count=sv;began=now;memset(stage,0,sizeof stage);}
   if(part<1||part!=next||pages!=total||pages>9||part>pages||
      sv!=count||sv<0||sv>pages*4||now-began>2000){next=0;return;}
   int base=4*(part-1);
   for(int i=0;i<4 && base+i<sv;i++){
    if(size<=7+4*i){next=0;return;}
    const char* signal=fields[7+4*i];
    int level=*signal?atoi(signal):0;
    stage[base+i]=constrain(level,0,99);
   }
   next++;
   if(part==pages){
    memcpy(cn,stage,sizeof cn);visible=sv;gotGsv=true;lastGsv=now;next=0;
   }
  }
 }
 void good(){if(!acquired && ++streak>=3)acquired=true;}
 void lost(){streak=0;}
} sky;
