#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <string.h>
#include "ShieldioFont.h"

// Replays a pure scene callback once per band. No heap, no full-screen clear.
template<uint8_t Pages> class ShieldioBuffered {
  static_assert(Pages == 1 || Pages == 2 || Pages == 4 || Pages == 8, "Pages must divide 8");
  uint8_t bytes_[128 * Pages];
  uint8_t page_, address_;
  bool commands(const uint8_t* p, uint8_t n) {
    Wire.beginTransmission(address_); Wire.write((uint8_t)0);
    for (uint8_t i=0;i<n;++i) Wire.write(p[i]);
    return Wire.endTransmission()==0;
  }
  bool flush() {
    for(uint8_t p=0;p<Pages;++p) {
      uint8_t cmd[]={0x21,0,127,0x22,(uint8_t)(page_+p),(uint8_t)(page_+p)};
      if(!commands(cmd,sizeof(cmd))) return false;
      for(uint16_t x=0;x<128;) {
        Wire.beginTransmission(address_); Wire.write((uint8_t)0x40);
        for(uint8_t n=0;n<24 && x<128;++n,++x) Wire.write(bytes_[(uint16_t)p*128+x]);
        if(Wire.endTransmission()!=0) return false;
      }
    }
    return true;
  }
public:
  explicit ShieldioBuffered(uint8_t address=0x3C):page_(0),address_(address) {}
  static constexpr uint16_t bufferBytes(){return 128*Pages;}
  bool begin(uint32_t clock=400000UL) {
    Wire.begin(); Wire.setClock(clock);
#if defined(WIRE_HAS_TIMEOUT)
    Wire.setWireTimeout(25000UL,true);
#endif
    delay(30);
    const uint8_t init[]={0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0,0x40,0x8D,0x14,0x20,0,0xA1,0xC8,0xDA,0x12,0x81,0x7F,0xD9,0xF1,0xDB,0x40,0xA4,0xA6};
    if(!commands(init,sizeof(init))) return false;
    if(!frame([](ShieldioBuffered&){})) return false;
    const uint8_t on=0xAF; return commands(&on,1);
  }
  template<class Draw> bool frame(Draw draw) {
    for(page_=0;page_<8;page_+=Pages){
      memset(bytes_,0,sizeof(bytes_)); draw(*this);
      if(!flush()) return false;
    }
    return true;
  }
  void pixel(int32_t x,int32_t y,bool on=true){
    if(x<0 || x>=128 || y<8*page_ || y>=8*(page_+Pages)) return;
    uint16_t i=(uint16_t)(y/8-page_)*128+x;
    uint8_t mask=(uint8_t)(1U<<(y%8));
    if(on) bytes_[i]|=mask; else bytes_[i]&=(uint8_t)~mask;
  }
  void line(int16_t x0,int16_t y0,int16_t x1,int16_t y1,bool on=true){
    int32_t x=x0,y=y0,dx=(int32_t)x1-x0,dy=(int32_t)y1-y0;
    int8_t sx=dx<0?-1:1,sy=dy<0?-1:1;
    if(dx<0)dx=-dx;
    if(dy<0)dy=-dy;
    int32_t e=dx-dy;
    for(;;){pixel(x,y,on);if(x==x1 && y==y1)break;int32_t t=2*e;
      if(t>-dy){e-=dy;x+=sx;}if(t<dx){e+=dx;y+=sy;}}
  }
  void rect(int16_t x,int16_t y,int16_t w,int16_t h,bool filled=false,bool on=true){
    if(w<=0||h<=0)return;
    int32_t r=(int32_t)x+w-1,b=(int32_t)y+h-1;
    int32_t l=x<0?0:x,t=y<8*page_?8*page_:y;
    if(r>127)r=127;
    if(b>=8*(page_+Pages))b=8*(page_+Pages)-1;
    for(int32_t py=t;py<=b;++py)for(int32_t px=l;px<=r;++px)
      if(filled||px==x||px==(int32_t)x+w-1||py==y||py==(int32_t)y+h-1)pixel(px,py,on);
  }
  void circle(int16_t x,int16_t y,int16_t r,bool filled=false,bool on=true){
    if(r<0||r>143)return;
    int16_t dx=r,dy=0,e=1-r;
    while(dx>=dy){
      if(filled){
        for(int16_t i=-dx;i<=dx;++i){pixel((int32_t)x+i,(int32_t)y+dy,on);pixel((int32_t)x+i,(int32_t)y-dy,on);}
        for(int16_t i=-dy;i<=dy;++i){pixel((int32_t)x+i,(int32_t)y+dx,on);pixel((int32_t)x+i,(int32_t)y-dx,on);}
      }else{
        pixel((int32_t)x+dx,(int32_t)y+dy,on);pixel((int32_t)x-dx,(int32_t)y+dy,on);
        pixel((int32_t)x+dx,(int32_t)y-dy,on);pixel((int32_t)x-dx,(int32_t)y-dy,on);
        pixel((int32_t)x+dy,(int32_t)y+dx,on);pixel((int32_t)x-dy,(int32_t)y+dx,on);
        pixel((int32_t)x+dy,(int32_t)y-dx,on);pixel((int32_t)x-dy,(int32_t)y-dx,on);
      }
      ++dy;if(e<0)e+=2*dy+1;else{--dx;e+=2*(dy-dx)+1;}
    }
  }
  void text(int16_t x,int16_t y,const char* s,bool on=true){
    if(!s||y>=8*(page_+Pages)||(int32_t)y+7<8*page_)return;
    int32_t left=x;
    while(*s && left<128){
      uint8_t c=(uint8_t)*s++;if(c<32||c>126)c='?';
      if(left>=-7)for(uint8_t row=0;row<8;++row){
        uint8_t bits=pgm_read_byte(&shieldioFont[c][row]);
        for(uint8_t col=0;col<8;++col)if(bits&(1U<<col))pixel(left+col,(int32_t)y+row,on);
      }
      left+=8;
    }
  }
};
using ShieldioPageCanvas = ShieldioBuffered<1>;
using ShieldioHalfCanvas = ShieldioBuffered<4>;
using ShieldioFrameCanvas = ShieldioBuffered<8>;
