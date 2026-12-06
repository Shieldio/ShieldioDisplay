#include <cassert>
#include <iostream>
#include "ShieldioBuffered.h"
MockWire Wire;
template<class D> void scene(D& d){
  d.rect(-4,3,44,40);d.rect(42,10,35,30,true);
  d.circle(20,25,11,true);d.circle(20,25,5,true,false);
  d.circle(122,62,9);d.line(-12,-1,127,63);
  d.text(6,49,"Hello");d.text(110,60,"X");
}
template<class D> std::array<uint8_t,1024> run(unsigned passes){
  Wire=MockWire{};D d;assert(d.begin());assert(Wire.timeoutSet);
  unsigned count=0;Wire.dataBytes=0;
  assert(d.frame([&](D& v){++count;scene(v);}));
  assert(count==passes);assert(Wire.dataBytes==1024);assert(!Wire.bad);
  auto image=Wire.image;
  Wire.failAt=Wire.calls+3;
  assert(!d.frame([](D& v){scene(v);}));
  Wire.failAt=0;
  assert(d.frame([](D& v){scene(v);}));
  assert(Wire.image==image);
  assert(d.frame([](D&){}));
  for(auto b:Wire.image)assert(b==0);
  std::cout<<"buffer="<<D::bufferBytes()<<", object="<<sizeof(D)<<", passes="<<passes<<"\n";
  return image;
}
int main(){
  static_assert(sizeof(ShieldioPageCanvas)==130,"unexpected page overhead");
  static_assert(sizeof(ShieldioHalfCanvas)==514,"unexpected half overhead");
  static_assert(sizeof(ShieldioFrameCanvas)==1026,"unexpected full overhead");
  auto a=run<ShieldioPageCanvas>(8),b=run<ShieldioHalfCanvas>(2),c=run<ShieldioFrameCanvas>(1);
  assert(a==b&&b==c);
  assert(a[25/8*128+20] == (b[25/8*128+20]));
  assert(a[0]!=255);
  std::cout<<"Equivalent frames, clipping, retry and blank frame passed\n";
}
