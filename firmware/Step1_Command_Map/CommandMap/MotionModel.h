#pragma once
#include <stdint.h>
#include <math.h>
namespace Demo {
enum Op : uint8_t { STOP, FORWARD, REVERSE, RIGHT, LEFT, HOME };
enum State : uint8_t { READY, RUNNING, COMPLETE, CANCELLED, FAULT };
struct Pose { float x=0,y=0,heading=0,path=0; };
struct Model {
  Pose pose{}; uint32_t id=0,start=0,last=0,duration=0; Op op=STOP; State state=READY;
  float moved=0,turned=0; uint8_t reason=0;
  void begin(uint32_t newId,Op action,uint32_t ms,uint32_t now) {
    id=newId; op=action; start=last=now; duration=ms; moved=turned=0; reason=0;
    if(action==HOME){pose=Pose{};state=COMPLETE;return;}
    state=RUNNING;
  }
  void advance(uint32_t now,float cmps,float degps){
    if(state!=RUNNING)return;
    uint32_t elapsed=now-start, prev=last-start;
    if(elapsed>duration)elapsed=duration;
    if(prev>duration)prev=duration;
    if(elapsed<prev)return;
    float dt=(elapsed-prev)*.001f; last=start+elapsed;
    if(op==FORWARD||op==REVERSE){float d=cmps*dt*(op==FORWARD?1:-1);float r=pose.heading*0.017453292519943295f;pose.x+=d*sinf(r);pose.y+=d*cosf(r);pose.path+=fabsf(d);moved+=d;}
    else if(op==RIGHT||op==LEFT){float a=degps*dt*(op==RIGHT?1:-1);pose.heading=fmodf(pose.heading+a,360.0f);if(pose.heading<0)pose.heading+=360.0f;turned+=a;}
    if(elapsed>=duration)state=COMPLETE;
  }
  void cancel(uint8_t why){if(state==RUNNING){state=CANCELLED;reason=why;}}
  uint32_t elapsed()const{return last-start;}
};
inline bool newer(uint32_t a,uint32_t b){return a!=0 && (int32_t)(a-b)>0;}
}
