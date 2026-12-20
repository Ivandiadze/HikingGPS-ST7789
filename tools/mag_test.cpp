#include "../src/magnetometer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace Magnetometer;

static int regs[128][64];
static int badWrite=-1;
int rd(int a,int r){return regs[a][r];}
bool wr(int a,int r,int v){
 if(r==badWrite)return false;
 regs[a][r]=v;
 return true;
}
bool block(int a,int r,uint8_t* b,int n){
 for(int i=0;i<n;i++){
  int v=rd(a,r+i);
  if(v<0)return false;
  b[i]=v;
 }
 return true;
}
void check(int chip,int start,const int* bytes){
 float xyz[3];
 for(int i=0;i<6;i++)regs[chip][start+i]=bytes[i];
 assert(sample(chip,block,xyz));
 assert(xyz[0]==0x1234 && xyz[1]==-2 && xyz[2]==256);
 regs[chip][start+5]=-1;
 assert(!sample(chip,block,xyz));
}
int main(){
 memset(regs,-1,sizeof regs);
 assert(!begin(rd,wr));
 regs[QMC_P][0]=0x81;
 assert(!begin(rd,wr) && rd(QMC_P,10)==-1);
 regs[QMC_P][0]=0x80;
 badWrite=0x29;
 assert(!begin(rd,wr));
 badWrite=-1;
 assert(begin(rd,wr)==QMC_P && rd(QMC_P,41)==6 && rd(QMC_P,11)==8 && rd(QMC_P,10)==0xc5);
 const int little[]={0x34,0x12,254,255,0,1};
 float xyz[3];
 regs[QMC_P][9]=1;
 check(QMC_P,1,little);
 regs[QMC_P][6]=1;
 const char* reason=nullptr;
 regs[QMC_P][9]=0;
 assert(!sample(QMC_P,block,xyz,&reason) && !strcmp(reason,"NOT_READY"));
 regs[QMC_P][9]=3;
 assert(!sample(QMC_P,block,xyz,&reason) && !strcmp(reason,"OVERFLOW"));
 regs[QMC_P][9]=-1;
 assert(!sample(QMC_P,block,xyz,&reason) && !strcmp(reason,"IO"));
 regs[QMC_P][0]=-1;
 regs[QMC_L][13]=255;
 assert(begin(rd,wr)==QMC_L && rd(QMC_L,11)==1 && rd(QMC_L,9)==0x15);
 regs[QMC_L][6]=5;
 check(QMC_L,0,little);
 regs[HMC][10]='H';regs[HMC][11]='4';regs[HMC][12]='2';
 assert(begin(rd,wr)==QMC_L);
 regs[HMC][12]='3';
 assert(begin(rd,wr)==HMC && rd(HMC,2)==0);
 const int big[]={0x12,0x34,1,0,255,254};
 check(HMC,3,big);
 regs[HMC][8]=254;regs[HMC][3]=0xf0;regs[HMC][4]=0;
 assert(!sample(HMC,block,xyz));
 puts("Three magnetometer drivers OK");
}
