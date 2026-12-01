#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <Servo.h>
#include "controller.h"
Conveyor ctl; Debounce eyeFilter,resetFilter;Servo gate;

void lcdNibble(uint8_t n,bool data) {
 uint8_t b=(n<<4)|8|(data?1:0);
 Wire.beginTransmission(0x27);Wire.write(b|4);Wire.write(b);Wire.endTransmission();delayMicroseconds(50);
}
void lcdByte(uint8_t b,bool data=false) {lcdNibble(b>>4,data);lcdNibble(b&15,data);}
void lcdInit() {
 delay(50);lcdNibble(3,false);delay(5);lcdNibble(3,false);delayMicroseconds(150);
 lcdNibble(3,false);lcdNibble(2,false);lcdByte(0x28);lcdByte(0x0c);lcdByte(6);lcdByte(1);delay(2);
}
void lcdLine(uint8_t row,const char *s) {
 lcdByte(row?0xc0:0x80);for(uint8_t i=0;i<16;++i) {lcdByte(*s?*s++:' ',true);}
}
void statusSPI(uint8_t value) {
 digitalWrite(10,LOW);SPI.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE0));
 SPI.transfer(value);SPI.endTransaction();digitalWrite(10,HIGH);
}

void setup() {
 Serial.begin(115200);pinMode(2,INPUT_PULLUP);pinMode(4,INPUT_PULLUP);pinMode(5,INPUT_PULLUP);
 pinMode(3,OUTPUT);analogWrite(3,0);pinMode(10,OUTPUT);digitalWrite(10,HIGH);
 gate.attach(6);gate.write(0);Wire.begin();SPI.begin();lcdInit();
 Serial.println("Conveyor: S=start X=stop R=reset; eye D2, emergency D4, reset D5");
}
void loop() {
 uint32_t now=millis();char cmd=Serial.available()?Serial.read():0;
 ctl.tick(now,eyeFilter.update(!digitalRead(2),now),!digitalRead(4),resetFilter.update(!digitalRead(5),now),cmd,analogRead(A0)>512);
 analogWrite(3,ctl.pwm);gate.write(ctl.diverter?90:0);
 static uint32_t last=0;
 if(uint32_t(now-last)>=250) {
  last=now;statusSPI(ctl.state==Conveyor::FAULT?4:ctl.state==Conveyor::RUN?2:1);
  char line[17];snprintf(line,sizeof(line),"State:%d PWM:%u",ctl.state,ctl.pwm);lcdLine(0,line);
  snprintf(line,sizeof(line),"Sorted:%lu",(unsigned long)ctl.completed);lcdLine(1,line);
  Serial.print("state=");Serial.print(ctl.state);Serial.print(" queued=");Serial.print(ctl.jobs.count);
  Serial.print(" completed=");Serial.print(ctl.completed);Serial.print(" fault=");Serial.println(ctl.reason);
 }
}
