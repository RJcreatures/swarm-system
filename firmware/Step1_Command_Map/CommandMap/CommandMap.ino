#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include "RobotConfig.h"
#include "Protocol.h"
#include "Dashboard.h"
using namespace Demo;
static_assert(DEVICE_ROLE>=0 && DEVICE_ROLE<=2,"Invalid role");
static_assert(NOMINAL_CM_S>0 && NOMINAL_DEG_S>0,"Invalid model rate");
static_assert(DRIVE_PWM>0 && DRIVE_PWM<=150 && TURN_PWM>0 && TURN_PWM<=150,"Use modest demo PWM");
WebServer server(80);
Model model;
uint32_t boot=0, statusSeq=0, gatewaySession=0, lastRadio=0, lastBrowser=0,lastSend=0,lastStatus=0;
uint32_t nextId=0; uint64_t browserSequence=0;
Command pending{}; Status remote{}; bool remoteSeen=false, synchronized=false, radioReady=false, pendingActive=false;
QueueHandle_t rxCommands=nullptr,rxStatuses=nullptr;
bool readyMotor=false;
static bool driving(){return DEVICE_ROLE!=1;}
static bool dashboard(){return DEVICE_ROLE!=2;}
static bool fresh(uint32_t now,uint32_t last,uint32_t limit){return last && uint32_t(now-last)<=limit;}
static void motor(uint8_t en,uint8_t a,uint8_t b,int pwm,bool invert){
  if(invert)pwm=-pwm;
  if(readyMotor && pwm==0)ledcWrite(en,0);
  digitalWrite(a,pwm>0?HIGH:LOW); digitalWrite(b,pwm<0?HIGH:LOW);
  if(readyMotor)ledcWrite(en,abs(pwm)); else digitalWrite(en,LOW);
}
static void outputs(int l,int r){if(!driving())return;motor(LEFT_EN,LEFT_IN1,LEFT_IN2,l,INVERT_LEFT);motor(RIGHT_EN,RIGHT_IN1,RIGHT_IN2,r,INVERT_RIGHT);}
static void stop(){outputs(0,0);}
static bool initMotor(){
  if(!driving())return true;
  for(uint8_t p:{LEFT_EN,LEFT_IN1,LEFT_IN2,RIGHT_EN,RIGHT_IN1,RIGHT_IN2}){pinMode(p,OUTPUT);digitalWrite(p,LOW);}
  if(!ledcAttach(LEFT_EN,2000,8))return false;
  ledcWrite(LEFT_EN,0);
  if(!ledcAttach(RIGHT_EN,2000,8))return false;
  ledcWrite(RIGHT_EN,0);readyMotor=true;return true;
}
static void driveFor(Op op){switch(op){case FORWARD:outputs(DRIVE_PWM,DRIVE_PWM);break;case REVERSE:outputs(-DRIVE_PWM,-DRIVE_PWM);break;case RIGHT:outputs(TURN_PWM,-TURN_PWM);break;case LEFT:outputs(-TURN_PWM,TURN_PWM);break;default:stop();}}
static void tickModel(uint32_t now){
  if(model.state!=RUNNING)return;
  // On deadline/heartbeat loss, stop outputs and integrate only the bounded model interval.
  uint32_t last=DEVICE_ROLE==2?lastRadio:lastBrowser;
  uint32_t limit=DEVICE_ROLE==2?RADIO_TIMEOUT_MS:BROWSER_TIMEOUT_MS;
  bool lost=!fresh(now,last,limit);
  if(lost){stop();uint32_t cutoff=last+limit; if(uint32_t(cutoff-model.start)<=uint32_t(now-model.start))model.advance(cutoff,NOMINAL_CM_S,NOMINAL_DEG_S);if(model.state==COMPLETE){model.state=CANCELLED;model.reason=2;}else model.cancel(2);return;}
  model.advance(now,NOMINAL_CM_S,NOMINAL_DEG_S);
  if(model.state!=RUNNING)stop();
}
static Status snapshot(){Status s{};s.magic=MAGIC;s.robotBoot=boot;s.session=gatewaySession;s.id=model.id;s.seq=++statusSeq;s.elapsed=model.elapsed();s.duration=model.duration;s.op=model.op;s.state=model.state;s.reason=model.reason;s.x=model.pose.x;s.y=model.pose.y;s.heading=model.pose.heading;s.path=model.pose.path;s.moved=model.moved;s.turned=model.turned;return s;}
static void onReceive(const esp_now_recv_info_t *info,const uint8_t *data,int len){
  if(!info||memcmp(info->src_addr,PEER_MAC,6)!=0)return;
  if(DEVICE_ROLE==2&&len==sizeof(Command)){Command c;memcpy(&c,data,sizeof c);if(valid(c,MAX_RUN_MS))xQueueSend(rxCommands,&c,0);}
  else if(DEVICE_ROLE==1&&len==sizeof(Status)){Status s;memcpy(&s,data,sizeof s);if(s.magic==MAGIC&&s.robotBoot&&s.op<=HOME&&s.state<=FAULT)xQueueSend(rxStatuses,&s,0);}
}
static bool initRadio(){
  if(DEVICE_ROLE==0)return true;
  bool configured=false;for(uint8_t b:PEER_MAC)configured|=(b!=0);
  if(!configured){Serial.println("Set PEER_MAC before using ESP-NOW.");return false;}
  rxCommands=xQueueCreate(8,sizeof(Command));rxStatuses=xQueueCreate(8,sizeof(Status));
  if(!rxCommands||!rxStatuses||esp_now_init()!=ESP_OK)return false;
  esp_now_peer_info_t peer{};memcpy(peer.peer_addr,PEER_MAC,6);peer.channel=RADIO_CHANNEL;peer.ifidx=WIFI_IF_STA;peer.encrypt=false;
  if(esp_now_add_peer(&peer)!=ESP_OK)return false;
  return esp_now_register_recv_cb(onReceive)==ESP_OK;
}
static void sendCommand(const Command& c){if(radioReady)esp_now_send(PEER_MAC,reinterpret_cast<const uint8_t*>(&c),sizeof c);}
static void sendStatus(){if(radioReady){Status s=snapshot();esp_now_send(PEER_MAC,reinterpret_cast<const uint8_t*>(&s),sizeof s);}}
static void resetResult(uint32_t id, State state){model.id=id;model.op=STOP;model.state=state;model.reason=state==CANCELLED?1:0;model.start=model.last=model.duration=0;model.moved=model.turned=0;}
static void acceptRobot(Command c,uint32_t now){
  // A new gateway session must first send STOP; never move on an unsynchronized session.
  if(c.session!=gatewaySession){if(c.op!=STOP)return;stop();model.cancel(3);gatewaySession=c.session;resetResult(c.id,READY);lastRadio=now;return;}
  if(c.id==model.id){if(c.op==STOP){stop();model.cancel(1);}lastRadio=now;return;}
  if(!newer(c.id,model.id))return;
  if(c.op==STOP){stop();resetResult(c.id,CANCELLED);lastRadio=now;return;}
  if(model.state==RUNNING)return;
  lastRadio=now;model.begin(c.id,(Op)c.op,c.duration,now);if(model.state==RUNNING)driveFor(model.op);
}
static void handleRadio(uint32_t now){
  if(!radioReady)return;
  if(DEVICE_ROLE==2){Command c;while(xQueueReceive(rxCommands,&c,0)==pdTRUE)acceptRobot(c,now);if(now-lastSend>=150){lastSend=now;sendStatus();}}
  if(DEVICE_ROLE==1){Status s;while(xQueueReceive(rxStatuses,&s,0)==pdTRUE){
    if(s.session!=boot)continue;
    if(remoteSeen&&s.robotBoot==remote.robotBoot&&!newer(s.seq,remote.seq))continue;
    if(remoteSeen&&s.robotBoot!=remote.robotBoot){synchronized=false;pendingActive=false;pending={MAGIC,boot,++nextId,0,STOP};}
    remote=s;remoteSeen=true;lastStatus=now;
    if(s.id==pending.id&&pending.op==STOP&&s.state!=RUNNING)synchronized=true;
    if(pendingActive&&s.id==pending.id&&s.state!=RUNNING){pendingActive=false;}
  }
  if(!fresh(now,lastStatus,1000)){if(synchronized||pendingActive){pendingActive=false;synchronized=false;pending={MAGIC,boot,++nextId,0,STOP};}}
  if(pendingActive&&!fresh(now,lastBrowser,BROWSER_TIMEOUT_MS)){pending.op=STOP;pending.duration=0;pendingActive=false;}
  // Retransmit command/STOP. An old completed motion never restarts on duplicate ID.
  if(now-lastSend>=100){lastSend=now;sendCommand(pending);}
  }
}
static bool digits(const String&s){if(!s.length())return false;for(unsigned i=0;i<s.length();i++)if(s[i]<'0'||s[i]>'9')return false;return true;}
static uint64_t requestSeq(){String s=server.arg("seq");if(!digits(s)||s.length()>16)return 0;return strtoull(s.c_str(),nullptr,10);}
static void apiCommand(){
  uint64_t seq=requestSeq();if(!seq||seq<=browserSequence){server.send(409,"text/plain","Old command ignored");return;}
  String op=server.arg("op"),value=server.arg("value");
  if(!digits(value)||value.length()>3){server.send(400,"text/plain","Use a positive whole number");return;}
  Op action=op=="forward"?FORWARD:op=="reverse"?REVERSE:op=="right"?RIGHT:op=="left"?LEFT:op=="home"?HOME:STOP;
  int n=value.toInt();float rate=(action==FORWARD||action==REVERSE)?NOMINAL_CM_S:NOMINAL_DEG_S;
  uint32_t duration=action==HOME?0:(uint32_t)lroundf(n*1000.f/rate);
  if(action==STOP||(action!=HOME&&(n<=0||duration==0||duration>MAX_RUN_MS))){server.send(400,"text/plain","Invalid or too long; max five seconds per command");return;}
  uint32_t now=millis();
  if(DEVICE_ROLE==1&&(!radioReady||!synchronized||!fresh(now,lastStatus,1000)||pendingActive||remote.state==RUNNING||remote.id!=pending.id)){server.send(409,"text/plain","Robot offline, synchronizing or busy");return;}
  if(DEVICE_ROLE==0&&model.state==RUNNING){server.send(409,"text/plain","Robot busy; stop first");return;}
  browserSequence=seq;lastBrowser=now;uint32_t id=++nextId;if(!id)id=++nextId;
  if(DEVICE_ROLE==0){gatewaySession=boot;model.begin(id,action,duration,now);if(model.state==RUNNING)driveFor(action);}
  else{pending={MAGIC,boot,id,duration,(uint8_t)action};pendingActive=true;sendCommand(pending);}
  server.send(200,"application/json",String("{\"id\":")+id+"}");
}
static void apiStop(){
  uint64_t seq=requestSeq();if(seq>browserSequence)browserSequence=seq;
  if(DEVICE_ROLE==0){stop();model.advance(millis(),NOMINAL_CM_S,NOMINAL_DEG_S);model.cancel(1);}
  else{pending.op=STOP;pending.duration=0;pendingActive=false;sendCommand(pending);}
  server.send(200,"application/json","{\"stopRequested\":true}");
}
static void apiStatus(){
  uint32_t now=millis();lastBrowser=now;
  Status s=DEVICE_ROLE==0?snapshot():remote;
  bool online=DEVICE_ROLE==0||fresh(now,lastStatus,1000);
  String j="{";j+="\"online\":";j+=online?"true":"false";
  j+=",\"ready\":";j+=(DEVICE_ROLE==0||(synchronized&&online))?"true":"false";
  j+=",\"awaiting\":";j+=(DEVICE_ROLE==1&&s.id!=pending.id)?"true":"false";
  j+=",\"boot\":"+String(s.robotBoot)+",\"id\":"+String(s.id)+",\"op\":"+String(s.op)+",\"state\":"+String(s.state)+",\"reason\":"+String(s.reason);
  j+=",\"elapsed\":"+String(s.elapsed)+",\"duration\":"+String(s.duration)+",\"x\":"+String(s.x,3)+",\"y\":"+String(s.y,3)+",\"heading\":"+String(s.heading,3)+",\"path\":"+String(s.path,3)+",\"moved\":"+String(s.moved,3)+",\"turned\":"+String(s.turned,3)+"}";
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",j);
}
void setup(){
  Serial.begin(115200);delay(200);boot=esp_random();if(!boot)boot=1;
  if(!initMotor()){Serial.println("PWM initialization failed. Motors disabled.");while(true){stop();delay(100);}}
  WiFi.mode(dashboard()?WIFI_AP_STA:WIFI_STA);WiFi.setSleep(false);
  Serial.print("Station MAC: ");Serial.println(WiFi.macAddress());
  if(dashboard()&&!WiFi.softAP(AP_NAME,AP_PASSWORD,RADIO_CHANNEL)){Serial.println("AP failed");while(true){stop();delay(100);}}
  if(esp_wifi_set_channel(RADIO_CHANNEL,WIFI_SECOND_CHAN_NONE)!=ESP_OK){Serial.println("Channel failed");while(true){stop();delay(100);}}
  radioReady=initRadio();
  if(DEVICE_ROLE==1){pending={MAGIC,boot,++nextId,0,STOP};}
  if(dashboard()){server.on("/",HTTP_GET,[]{server.send_P(200,"text/html",PAGE);});server.on("/api/command",HTTP_POST,apiCommand);server.on("/api/stop",HTTP_POST,apiStop);server.on("/api/status",HTTP_GET,apiStatus);server.begin();Serial.println(WiFi.softAPIP());}
}
void loop(){
  uint32_t now=millis();if(driving())tickModel(now);handleRadio(now);
  if(dashboard())server.handleClient();
  delay(1);
}
