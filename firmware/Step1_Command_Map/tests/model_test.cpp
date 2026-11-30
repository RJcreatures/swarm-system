#include "../CommandMap/Protocol.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace Demo;
static bool near(float a,float b){return fabsf(a-b)<0.001f;}
int main(){
 Model m; m.begin(1,FORWARD,5000,100);m.advance(2100,10,60);assert(m.state==RUNNING&&near(m.pose.y,20));m.advance(7000,10,60);assert(m.state==COMPLETE&&near(m.pose.y,50)&&near(m.pose.path,50));m.advance(9000,10,60);assert(near(m.pose.y,50));
 m.begin(2,RIGHT,1500,8000);m.advance(9500,10,60);assert(near(m.pose.heading,90)&&near(m.pose.path,50));
 m.begin(3,FORWARD,3000,10000);m.advance(13000,10,60);assert(near(m.pose.x,30)&&near(m.pose.y,50));
 m.begin(4,REVERSE,1000,14000);m.advance(14500,10,60);m.cancel(1);m.advance(17000,10,60);assert(m.state==CANCELLED&&near(m.pose.x,25)&&near(m.pose.path,85)&&near(m.moved,-5));
 m.begin(5,LEFT,3000,18000);m.advance(21000,10,60);assert(near(m.pose.heading,270));
 m.begin(6,HOME,0,22000);assert(m.state==COMPLETE&&near(m.pose.x,0)&&near(m.pose.y,0)&&near(m.pose.heading,0)&&near(m.pose.path,0));
 m.begin(7,FORWARD,1000,UINT32_MAX-499);m.advance(500,10,60);assert(m.state==COMPLETE&&near(m.pose.y,10));
 Command c{MAGIC,1,1,5000,FORWARD};assert(valid(c,5000));c.duration=5001;assert(!valid(c,5000));c.op=HOME;c.duration=0;assert(valid(c,5000));c.op=99;assert(!valid(c,5000));assert(newer(2,1)&&!newer(1,1)&&!newer(1,2));
 std::cout<<"PASS motion model: forward, right/left turns, reverse, cancel, home, timer rollover, packet validation\n";
}
