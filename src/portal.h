#pragma once
#include "track.h"
struct QR {
 uint8_t size;
 uint8_t bits[172]; // version 5, up to 37x37
 bool dark(int x,int y)const{int k=y*size+x;return bits[k/8]&(1<<(k%8));}
};
enum ShareState { CLOSED, JOIN_NETWORK, OPEN_LINK, SHARE_ERROR, PAUSE_FIRST };
extern ShareState shareState;
constexpr uint32_t SHARE_IDLE=300000;
extern uint32_t shareTouched;
extern QR codes[2];
extern char networkName[24],networkKey[16];
bool startPortal(TrackData data);
void stopPortal();
void servePortal();
