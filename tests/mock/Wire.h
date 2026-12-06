#pragma once
#include <stdint.h>
#include <vector>
#include <array>
#define WIRE_HAS_TIMEOUT 1
struct MockWire {
  std::array<uint8_t,1024> image{};
  std::vector<uint8_t> tx;
  unsigned calls=0, failAt=0, dataBytes=0, page=0, x=0;
  bool bad=false, timeoutSet=false;
  void begin(){}
  void setClock(uint32_t){}
  void setWireTimeout(uint32_t us,bool reset){timeoutSet=(us==25000&&reset);}
  void beginTransmission(uint8_t){tx.clear();}
  void write(uint8_t b){tx.push_back(b);}
  uint8_t endTransmission(){
    if(++calls==failAt)return 4;
    if(tx.size()>32||tx.empty()){bad=true;return 4;}
    if(tx[0]==0&&tx.size()==7&&tx[1]==0x21&&tx[4]==0x22){x=tx[2];page=tx[5];}
    if(tx[0]==0x40)for(unsigned i=1;i<tx.size();i++){if(page>=8||x>=128){bad=true;return 4;}image[page*128+x++]=tx[i];++dataBytes;}
    return 0;
  }
};
extern MockWire Wire;
