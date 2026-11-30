#define DEVICE_ROLE 2
#include "../CommandMap/CommandMap.ino"
#include <cassert>
#include <iostream>
static bool near(float a,float b){return fabsf(a-b)<.001f;}
int main(){
  assert(initMotor());
  Command c{MAGIC,42,1,2000,FORWARD};acceptRobot(c,100);assert(model.state==READY); // session must synchronize
  acceptRobot({MAGIC,42,1,0,STOP},100);assert(model.state==READY&&gatewaySession==42);
  c.id=2;acceptRobot(c,200);assert(model.state==RUNNING);
  acceptRobot(c,400);tickModel(400);assert(near(model.pose.y,2)); // repeat doesn't restart
  acceptRobot(c,600);tickModel(600);assert(near(model.pose.y,4));
  tickModel(1100);assert(model.state==CANCELLED&&model.reason==2&&near(model.pose.y,8.5f));
  acceptRobot(c,1200);assert(model.state==CANCELLED); // stale retry doesn't move
  acceptRobot({MAGIC,42,3,1000,RIGHT},1300);assert(model.state==RUNNING);
  acceptRobot({MAGIC,42,3,0,STOP},1400);assert(model.state==CANCELLED);
  acceptRobot({MAGIC,42,3,1000,RIGHT},1500);assert(model.state==CANCELLED);
  acceptRobot({MAGIC,42,4,0,HOME},1600);assert(model.state==COMPLETE&&near(model.pose.y,0));
  std::cout<<"PASS simulated receiver: handshake, duplicate suppression, watchdog cancellation, STOP, home\n";
}
