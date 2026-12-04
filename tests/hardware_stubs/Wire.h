#pragma once
#include "Arduino.h"
#include <array>
#include <utility>
struct TwoWire {
 bool beginOk=true; int calls=0, failCall=-1, shortRead=-1; uint8_t address=0;
 int requestCount=0; uint16_t reg=0; std::vector<uint8_t> tx;
 std::array<uint8_t,65536> memory{};
 std::vector<std::pair<uint8_t,std::vector<uint8_t>>> transactions;
 bool begin(int sda,int scl,uint32_t speed=0) {
  events.push_back("begin:"+std::to_string(sda)+":"+std::to_string(scl)+":"+std::to_string(speed));return beginOk;
 }
 void beginTransmission(uint8_t a) {address=a;tx.clear();}
 size_t write(uint8_t v) {tx.push_back(v);return 1;}
 int endTransmission(bool=true) {
  transactions.emplace_back(address,tx); ++calls;
  if(calls==failCall)return 2;
  if(address==0x5D && tx.size()>=2) {reg=uint16_t(tx[0]<<8|tx[1]); if(tx.size()==3) memory[reg]=tx[2];}
  return 0;
 }
 size_t requestFrom(int,int n) {requestCount=n;return shortRead>=0?size_t(shortRead):size_t(n);}
 int read() {return requestCount-->0?memory[reg++]:-1;}
};
inline TwoWire Wire;
