#ifndef CONTROLLER_H
#define CONTROLLER_H
#include "support.h"
class Debounce {
 bool raw_=false, stable_=false; uint32_t changed_=0;
public:
 bool update(bool v,uint32_t now) { if(v!=raw_) { raw_=v;changed_=now; } if(uint32_t(now-changed_)>=25) stable_=raw_;return stable_; }
};
class Conveyor {
public:
 enum State { IDLE, RUN, FAULT };
 State state=IDLE; ByteQueue jobs={}; uint32_t completed=0;
 bool diverter=false; uint8_t pwm=0; const char *reason="none";
private:
 bool prev_=false, blocked_=false; uint32_t blockedAt_=0, travelAt_=0, gateAt_=0;
 void trip(const char *why) { state=FAULT;reason=why;pwm=0;diverter=false;jobs=ByteQueue{}; }
public:
 void tick(uint32_t now,bool eye,bool estop,bool reset,char command,bool reject) {
  if(estop) trip("ESTOP");
  if(state==FAULT) {
   if(!estop&&!eye&&(reset||command=='R')) { state=IDLE;reason="none";blocked_=false; }
   prev_=eye;return;
  }
  if(command=='X') { state=IDLE;pwm=0;diverter=false;jobs=ByteQueue{};blocked_=false; }
  if(command=='S'&&state==IDLE) { state=RUN;travelAt_=now; }
  if(state!=RUN) {prev_=eye;return;}
  pwm=180;
  if(eye&&!blocked_) {blocked_=true;blockedAt_=now;}
  if(!eye) blocked_=false;
  if(blocked_&&uint32_t(now-blockedAt_)>=1500) {trip("JAM");prev_=eye;return;}
  if(eye&&!prev_) {
   bool wasEmpty=jobs.count==0;
   if(!queue_push(&jobs,reject?1:0)) {trip("QUEUE_FULL");prev_=eye;return;}
   if(wasEmpty) travelAt_=now;
  }
  if(diverter&&uint32_t(now-gateAt_)>=350) diverter=false;
  if(jobs.count&&uint32_t(now-travelAt_)>=1000) {
   uint8_t job=0;queue_pop(&jobs,&job);++completed;diverter=job!=0;gateAt_=now;travelAt_=now;
  }
  prev_=eye;
 }
};
#endif
