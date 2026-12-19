#pragma once
#include <stdint.h>

namespace Magnetometer {
constexpr uint8_t HMC = 0x1e, QMC_L = 0x0d, QMC_P = 0x2c;
inline const char* name(uint8_t chip) {
 return chip==HMC ? "HMC5883L" : chip==QMC_P ? "QMC5883P" :
        chip==QMC_L ? "QMC5883L" : "NONE";
}

template<class Read, class Write>
uint8_t begin(Read rd, Write wr) {
 if(rd(HMC,10)=='H' && rd(HMC,11)=='4' && rd(HMC,12)=='3' &&
    wr(HMC,0,0x70) && wr(HMC,1,0x20) && wr(HMC,2,0)) return HMC;
 // QST Rev E sections 7.1 and 9.2. Suspend before changing modes,
 // set axis signs, automatic set/reset, +/-8 G, normal mode at 50 Hz.
 if(rd(QMC_P,0)==0x80 && wr(QMC_P,0x0a,0) && wr(QMC_P,0x29,6) &&
    wr(QMC_P,0x0b,8) && wr(QMC_P,0x0a,0xc5) && rd(QMC_P,0x0a)==0xc5)
   return QMC_P;
 // 0xff alone is ambiguous. Verify the mode register as well.
 if(rd(QMC_L,13)==255 && wr(QMC_L,11,1) && wr(QMC_L,9,0x15) &&
    rd(QMC_L,9)==0x15) return QMC_L;
 return 0;
}

template<class Fetch>
bool sample(uint8_t chip, Fetch readBytes, float raw[3]) {
 uint8_t b[6];
 if(chip==HMC) {
  if(!readBytes(chip,3,b,6)) return false;
  const int index[3]={0,4,2}; // HMC returns X,Z,Y, high byte first
  for(int i=0;i<3;i++) {
   int k=index[i];
   raw[i]=int16_t(b[k]*256+b[k+1]);
   if(raw[i]==-4096) return false;
  }
 } else {
  if(chip!=QMC_P && chip!=QMC_L) return false;
  uint8_t status;
  if(!readBytes(chip,chip==QMC_P?9:6,&status,1) || !(status&1)) return false;
  // Drain even on overflow so the L variant can refresh its registers.
  if(!readBytes(chip,chip==QMC_P?1:0,b,6) || (status&2)) return false;
  for(int i=0;i<3;i++) {
   raw[i]=int16_t(b[2*i+1]*256+b[2*i]);
   if(chip==QMC_P && (raw[i]<-30000 || raw[i]>30000)) return false;
  }
 }
 return true;
}
}
