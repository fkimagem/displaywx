#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cinttypes>
using String = std::string;
#define log_e(...) ((void)0)
#define log_w(...) ((void)0)
#define log_d(...) ((void)0)
#define ARDUHAL_LOG_LEVEL 0
#define ARDUHAL_LOG_LEVEL_ERROR 1
inline uint32_t millis() { static uint32_t ticks=0; return ++ticks; }
inline std::vector<std::string> events;
#define OUTPUT 1
#define INPUT 0
#define HIGH 1
#define LOW 0
inline bool digitalPinCanOutput(int p) { return p >= 0 && p < 49 && p != 46; }
inline bool digitalPinIsValid(int p) { return p >= 0 && p < 49; }
inline void pinMode(int p,int m) { events.push_back("mode:"+std::to_string(p)+":"+std::to_string(m)); }
inline void digitalWrite(int p,int v) { events.push_back("gpio:"+std::to_string(p)+":"+std::to_string(v)); }
inline void delay(unsigned n) { events.push_back("delay:"+std::to_string(n)); }
inline uint8_t lowByte(unsigned v) { return uint8_t(v); }
inline uint8_t highByte(unsigned v) { return uint8_t(v>>8); }
inline long map(long x,long a,long b,long c,long d) { return (x-a)*(d-c)/(b-a)+c; }
struct SerialMock {
 template<class T> void print(T) {}
 template<class T> void println(T) {}
 template<class... A> void printf(const char*,A...) {}
};
inline SerialMock Serial;
