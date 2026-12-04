#pragma once
#include "FS.h"
#include "SPI.h"
#include "sd_defines.h"
struct SDMock : fs::FS {
    SDMock():fs::FS(std::make_shared<fs::FSImpl>()){}
    bool mounted=false, beginOk=true;
    int lastCs=-1, beginCalls=0, endCalls=0;
    bool begin(uint8_t cs, SPIClass &, uint32_t, const char *, uint8_t, bool) {
        lastCs=cs; ++beginCalls; mounted=beginOk; return mounted;
    }
    sdcard_type_t cardType() { return mounted?CARD_SDHC:CARD_NONE; }
    void end() { ++endCalls; mounted=false; }
};
inline SDMock SD;
