#pragma once
#include "Arduino.h"
#include <deque>
#include <array>
#include <cassert>

#define MSBFIRST 1
#define SPI_MODE0 0
struct SPISettings { SPISettings(uint32_t, int, int) {} };

// Scripted SDHC SPI device. Verifies that bus transfers occur while locked.
class SPIClass {
public:
    bool started=false, locked=false, selected=false, ready=false, noCard=false;
    int beginCalls=0, transactions=0, commands=0, highClocks=0;
    int lastSs=-99, lastCommand=-1;
    bool multiWrite=false;
    uint32_t writeSector=0;
    std::deque<uint8_t> reply;
    std::array<std::array<uint8_t,512>,8> sectors{};
    bool begin(int=-1,int=-1,int=-1,int ss=-1) { started=true; ++beginCalls; lastSs=ss; return true; }
    void *bus() { return started ? this : nullptr; }
    void setHwCs(bool enabled) { assert(!enabled); }
    void beginTransaction(SPISettings) { assert(!locked); locked=true; ++transactions; }
    void endTransaction() { assert(locked); locked=false; }
    uint8_t transfer(uint8_t) {
        assert(locked);
        if (!selected) { highClocks+=8; return 0xFF; }
        if (reply.empty()) return 0xFF;
        auto value=reply.front(); reply.pop_front(); return value;
    }
    uint16_t transfer16(uint16_t) { uint16_t hi=transfer(0xFF); return uint16_t((hi<<8)|transfer(0xFF)); }
    uint32_t transfer32(uint32_t) { uint32_t hi=transfer16(0xFFFF); return (hi<<16)|transfer16(0xFFFF); }
    void transferBytes(const uint8_t *, uint8_t *out, size_t length) { for(size_t i=0;i<length;++i) out[i]=transfer(0xFF); }
    void write(uint8_t) { assert(locked && selected); }
    void write16(uint16_t) { assert(locked && selected); reply.push_back(5); }
    void writeBytes(const uint8_t *data, size_t length) {
        assert(locked && selected);
        if(length==512) {
            assert(writeSector<sectors.size());
            std::copy(data,data+512,sectors[writeSector].begin());
            if(multiWrite) ++writeSector;
            return;
        }
        assert(length==6 || length==7);
        ++commands;
        lastCommand=data[0]&0x3F;
        const uint32_t argument=(uint32_t(data[1])<<24)|(uint32_t(data[2])<<16)|(uint32_t(data[3])<<8)|data[4];
        if(noCard) return;
        switch(lastCommand) {
        case 0: ready=false; reply.push_back(1); break;
        case 59: reply.push_back(5); break; // old card: CRC checking unsupported
        case 8: reply.insert(reply.end(),{1,0,0,1,0xAA}); break;
        case 58: reply.insert(reply.end(),{uint8_t(ready?0:1),0x40,0x10,0,0}); break;
        case 55: reply.push_back(ready?0:1); break;
        case 41: ready=true; reply.push_back(0); break;
        case 42: reply.push_back(0); break;
        case 9:
            reply.insert(reply.end(),{0,0xFE,0x40});
            for(int i=1;i<16;++i) reply.push_back(0);
            reply.insert(reply.end(),{0,0}); break;
        case 17: case 18:
            reply.push_back(0);
            for(uint32_t i=0;i<(lastCommand==17?1u:2u);++i) {
                assert(argument+i<sectors.size());
                reply.push_back(0xFE);
                reply.insert(reply.end(),sectors[argument+i].begin(),sectors[argument+i].end());
                reply.insert(reply.end(),{0,0});
            }
            break;
        case 24: case 25:
            reply.push_back(0); writeSector=argument; multiWrite=lastCommand==25; break;
        case 12: case 23: reply.push_back(0); break;
        case 13: reply.insert(reply.end(),{0,0}); break;
        default: std::fprintf(stderr,"Unexpected SD command: %d\n",lastCommand); assert(false);
        }
    }
};
inline SPIClass SPI;
