// Shieldio RED OLED benchmark. Select MODE and I2C_HZ, recompile each run.
#include <ShieldioDisplay.h>
#include <ShieldioBuffered.h>
#include <stdio.h>
#define MODE 2
#define I2C_HZ 400000UL
#if MODE == 0 || MODE == 1
ShieldioCanvas screen;
#elif MODE == 2
ShieldioPageCanvas screen;
#elif MODE == 3
ShieldioHalfCanvas screen;
#elif MODE == 4
ShieldioFrameCanvas screen;
#else
#error Invalid MODE
#endif
extern char __heap_start;
extern char *__brkval;
int freeRam(){char top;return &top-(__brkval?__brkval:&__heap_start);}
uint32_t frames=0, errors=0, elapsed=0, worst=0;
int minRam=32767;
template<class D> void dice(D& d,uint32_t n){
  for(int i=0;i<3;i++){
    int x=i*42+1;
    d.rect(x,4,40,40);
    int val=(n+i*2)%6+1;
    if(val%2)d.circle(x+20,24,3,true);
    if(val>=2){d.circle(x+10,14,3,true);d.circle(x+30,34,3,true);}
    if(val>=4){d.circle(x+30,14,3,true);d.circle(x+10,34,3,true);}
    if(val==6){d.circle(x+10,24,3,true);d.circle(x+30,24,3,true);}
  }
}
void setup(){
  pinMode(5,OUTPUT);pinMode(6,OUTPUT);
  Serial.begin(115200);
#if MODE < 2
  screen.begin();Wire.setClock(I2C_HZ);
#else
  if(!screen.begin(I2C_HZ))Serial.println(F("INIT FAIL"));
#endif
  Serial.print(F("BOOT,mode="));Serial.print(MODE);
  Serial.print(F(",clock="));Serial.print(I2C_HZ);
  Serial.print(F(",object_bytes="));Serial.print(sizeof(screen));
  Serial.print(F(",free_ram="));Serial.println(freeRam());
}
void loop(){
  char label[17];snprintf(label,sizeof(label),"Frame %lu",(unsigned long)frames);
  digitalWrite(5,HIGH);
  uint32_t t=micros();bool ok=true;
#if MODE < 2
  screen.clear();
#if MODE == 0
  screen.render(); // deliberate blank frame, like the old clear block
#endif
  dice(screen,frames);screen.text(0,7,label);screen.render();
#else
  ok=screen.frame([&](decltype(screen)& d){dice(d,frames);d.text(0,56,label);});
#endif
  uint32_t dt=micros()-t;
  digitalWrite(5,LOW);digitalWrite(6,frames&1);
#if defined(WIRE_HAS_TIMEOUT)
  if(Wire.getWireTimeoutFlag()){ok=false;Wire.clearWireTimeoutFlag();}
#endif
  if(!ok)++errors;
  elapsed+=dt;if(dt>worst)worst=dt;
  int ram=freeRam();if(ram<minRam)minRam=ram;
  ++frames;
  if(frames%100==0){
    Serial.print(frames);Serial.print(',');Serial.print(elapsed/100);
    Serial.print(',');Serial.print(worst);Serial.print(',');Serial.print(errors);
    Serial.print(',');Serial.println(minRam);
    elapsed=0;worst=0;
  }
}
