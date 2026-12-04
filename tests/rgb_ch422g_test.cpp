#include "../src/boards/waveshare_rgb_ch422g.h"
#include "../src/touch/gt911/TAMC_GT911.h"
#include <cassert>
#include <iostream>
#include <algorithm>
#include <thread>

void resetMock() { Wire=TwoWire{}; events.clear(); }
void configure() {
 Wire.memory[0x8048]=0x20; Wire.memory[0x8049]=3; // 800
 Wire.memory[0x804A]=0xE0; Wire.memory[0x804B]=1; // 480
}
int main() {
 resetMock();
 {
  WaveshareRgbCh422g board;
  assert(!board.setBacklight(true));
  assert(board.begin());
  const std::vector<std::pair<uint8_t,std::vector<uint8_t>>> expected{
   {0x38,{0xFB}},{0x23,{0x0F}},{0x24,{1}},{0x38,{0xF3}},{0x38,{0xFB}},{0x38,{0xF9}},{0x38,{0xFB}}};
  assert(Wire.transactions==expected);
  const std::vector<std::string> sequence{"begin:8:9:400000","delay:10","delay:100","mode:4:1","gpio:4:0","delay:10","delay:100","delay:200","mode:4:0","delay:50"};
  assert(events==sequence);
  assert(board.setBacklight(true)); assert(Wire.transactions.back().second[0]==0xFF);
  Wire.failCall=Wire.calls+1;assert(!board.setBacklight(false));
  Wire.failCall=-1;assert(board.setBacklight(false));assert(Wire.transactions.back().second[0]==0xFB);
  const auto toggle=[&board] {for(int i=0;i<100;++i)assert(board.setBacklight(i%2));};
  std::thread a(toggle),b(toggle);a.join();b.join();
   for(size_t i=7;i<Wire.transactions.size();++i)assert((Wire.transactions[i].second[0]&0xFB)==0xFB);
 }
 for(int fail=1;fail<=7;++fail) {
  resetMock();Wire.failCall=fail;WaveshareRgbCh422g board;
  assert(!board.begin());assert(!board.setBacklight(true));
   if(fail>=6)assert(events.back()=="mode:4:0");
 }
 resetMock();Wire.beginOk=false;{WaveshareRgbCh422g board;assert(!board.begin());assert(Wire.transactions.empty());}
 resetMock();{WaveshareRgbCh422g board;assert(board.begin(false));assert(Wire.transactions.size()==5);assert(std::none_of(events.begin(),events.end(),[](const auto&s){return s.rfind("mode:", 0) == 0;}));assert(board.setBacklight(true));}
 resetMock();configure();
 {
  TAMC_GT911 touch(TAMC_GT911::ResetMode::External,800,480);
  assert(touch.beginAfterReset());assert(events.empty());assert(touch.m_savedX==800&&touch.m_savedY==480);
  assert(Wire.transactions.back().second==std::vector<uint8_t>({0x81,0x00,1}));
  Wire.memory[GT911_POINT_INFO]=0x81;Wire.memory[GT911_POINT_1]=2;
  Wire.memory[GT911_POINT_1+1]=123;Wire.memory[GT911_POINT_1+3]=45;
  touch.read();assert(touch.isTouched&&touch.touches==1);assert(touch.points[0].x==123&&touch.points[0].y==45);
 }
 for(int fail=1;fail<=5;++fail) {
  resetMock();configure();Wire.failCall=fail;
  TAMC_GT911 touch(TAMC_GT911::ResetMode::External,800,480);assert(!touch.beginAfterReset());assert(events.empty());
 }
 resetMock();configure();Wire.shortRead=0;{TAMC_GT911 touch(TAMC_GT911::ResetMode::External,800,480);assert(!touch.beginAfterReset());}
 resetMock();configure();{TAMC_GT911 touch(19,20,0,0,800,480);touch.begin();
  assert(events==std::vector<std::string>({"begin:19:20:0","delay:10","delay:1","delay:5","delay:50","delay:50"}));}
 resetMock();configure();{TAMC_GT911 touch(19,20,4,38,800,480);touch.begin();
  assert(std::find(events.begin(),events.end(),"gpio:38:0")!=events.end());
  assert(std::find(events.begin(),events.end(),"mode:4:0")!=events.end());}
 std::cout<<"CH422G sequence/failures/concurrency and GT911 external/legacy: PASS\n";
}
