// Compile the real disk transport and session against a scripted SDHC device.
#include "../src/storage/expander_sd.cpp"
#include "../src/storage/sdsession.cpp"
#include <cassert>
#include <iostream>

static const ff_diskio_impl_t *disks[FF_VOLUMES]{};
static bool vfsRegistered=false, rejectVfs=false;
static int vfsUnregisters=0;
static fs::FS *published=nullptr;

extern "C" {
char CRC7(const char *, int) { return 0; }
unsigned short CRC16(const char *, int) { return 0; }
esp_err_t ff_diskio_get_drive(BYTE *drive) {
    for(BYTE i=0;i<FF_VOLUMES;++i) if(!disks[i]) { *drive=i; return ESP_OK; }
    return ESP_ERR_INVALID_STATE;
}
void ff_diskio_register(BYTE drive, const ff_diskio_impl_t *impl) { disks[drive]=impl; }
FRESULT f_mount(FATFS *fs, const char *name, BYTE) {
    if(!fs) return FR_OK;
    BYTE drive=BYTE(name[0]-'0');
    return disks[drive]->init(drive)==0 ? FR_OK : 3;
}
esp_err_t esp_vfs_fat_register(const char *, const char *, unsigned, FATFS **fs) {
    if(rejectVfs || vfsRegistered) return ESP_ERR_INVALID_STATE;
    static FATFS volume;
    vfsRegistered=true; *fs=&volume; return ESP_OK;
}
esp_err_t esp_vfs_fat_unregister_path(const char *) {
    assert(vfsRegistered); ++vfsUnregisters; vfsRegistered=false; return ESP_OK;
}
}

namespace displaywx { namespace storage {
void SdSession::publishCard() { published=filesystem(); }
void SdSession::concealCard() { published=nullptr; }
} }

class TestExpander : public GpioExpander {
public:
    explicit TestExpander(SPIClass &bus) : spi(bus) {}
    SPIClass &spi;
    bool ready=true, failHigh=false;
    int calls=0, failAfter=0;
    bool isReady() const override { return ready; }
    bool canOutput(uint8_t pin) const override { return pin==4; }
    bool configureOutput(uint8_t pin, bool high) override { return digitalWrite(pin,high); }
    bool digitalWrite(uint8_t pin, bool high) override {
        assert(pin==4);
        ++calls;
        if((failHigh && high) || (failAfter && calls>=failAfter)) return false;
        spi.selected=!high;
        return true;
    }
};

int main() {
    using displaywx::storage::SdSession;
    auto &session=SdSession::shared();
    int owner=0, stranger=0;
    SPIClass bus;
    TestExpander expander(bus), otherExpander(bus);
    SDConfig cfg;
    cfg.spi=&bus;
    cfg.cs=4; cfg.sck=4; cfg.miso=13; cfg.mosi=11;
    cfg.csType=GPIO_EXPANDER; cfg.expander=&expander;

    expander.ready=false;
    assert(!session.mount(cfg,&owner) && bus.beginCalls==0);
    expander.ready=true;
    SDConfig invalid=cfg; invalid.expander=nullptr;
    assert(!session.mount(invalid,&owner));
    invalid=cfg; invalid.csType=GPIO_DEFAULT;
    assert(!session.mount(invalid,&owner)); // native GPIO cannot carry expander pointer
    invalid=cfg; invalid.mosi=invalid.sck;
    assert(!session.mount(invalid,&owner));

    assert(session.mount(cfg,&owner)); // IO4 is distinct from GPIO4/SCK
    assert(session.isMounted() && published==session.filesystem());
    assert(bus.lastSs==-1 && SD.beginCalls==0 && !bus.selected);
    assert(bus.highClocks>=160 && !bus.locked);
    const int starts=bus.beginCalls, calls=expander.calls;
    assert(session.mount(cfg,&owner));
    assert(bus.beginCalls==starts && expander.calls==calls);
    SDConfig changed=cfg; changed.expander=&otherExpander;
    assert(!session.mount(changed,&owner));
    assert(!session.mount(cfg,&stranger) && !session.unmount(&stranger));

    std::array<uint8_t,512> payload{}, result{};
    for(size_t i=0;i<payload.size();++i) payload[i]=uint8_t(i*7);
    assert(disks[0]->write(0,payload.data(),2,1)==RES_OK);
    assert(disks[0]->read(0,result.data(),2,1)==RES_OK && result==payload);
    assert(!bus.selected && !bus.locked);

    std::array<uint8_t,1024> multi{}, multiResult{};
    for(size_t i=0;i<multi.size();++i) multi[i]=uint8_t(i*3+i/512);
    assert(disks[0]->write(0,multi.data(),3,2)==RES_OK);
    assert(disks[0]->read(0,multiResult.data(),3,2)==RES_OK && multi==multiResult);
    assert(!bus.selected && !bus.locked);

    // An I2C failure at deselection must turn a completed transfer into an error.
    expander.failHigh=true;
    assert(disks[0]->read(0,result.data(),2,1)==RES_ERROR);
    assert(disks[0]->read(0,result.data(),2,1)==RES_NOTRDY);
    assert(!session.unmount(&owner)); // CS still cannot be released
    expander.failHigh=false;
    assert(session.unmount(&owner));
    assert(!session.isMounted() && !published && !bus.selected && !disks[0]);
    assert(bus.started); // never owns or closes the sketch's bus

    // Failure at selection: no command may go to another selected SPI device.
    assert(session.mount(cfg,&owner));
    int commands=bus.commands;
    expander.failAfter=expander.calls+1;
    assert(disks[0]->read(0,result.data(),2,1)==RES_ERROR);
    assert(bus.commands==commands && !bus.locked);
    expander.failAfter=0;
    assert(session.unmount(&owner));

    // Missing card cleanup, and mounting again on the same prepared SPI.
    bus.noCard=true;
    assert(!session.mount(cfg,&owner));
    assert(!published && !vfsRegistered && !disks[0] && !bus.selected);
    bus.noCard=false;
    assert(session.mount(cfg,&owner));
    assert(session.unmount(&owner));

    // A failed mount retains ownership if CS cleanup itself fails.
    expander.failAfter=expander.calls+4;
    assert(!session.mount(cfg,&owner));
    assert(!session.mount(cfg,&owner));
    assert(!session.unmount(&stranger));
    expander.failAfter=0;
    assert(session.unmount(&owner));

    // An occupied mountpoint must not be unregistered by our failure cleanup.
    const int unregistrations=vfsUnregisters;
    rejectVfs=true;
    assert(!session.mount(cfg,&owner));
    assert(vfsUnregisters==unregistrations && !disks[0]);
    rejectVfs=false;

    // Existing SPI, new GPIO CS: native API still uses SD.h and the actual pin.
    cfg.initializeSPI=false; cfg.csType=GPIO_DEFAULT; cfg.expander=nullptr; cfg.cs=10;
    assert(session.mount(cfg,&owner));
    assert(SD.lastCs==10 && published==&SD);
    assert(session.unmount(&owner));
    assert(SD.endCalls==1);
    SD.beginOk=false;
    assert(!session.mount(cfg,&owner));
    assert(!session.filesystem());
    SD.beginOk=true;
    cfg.csType=GPIO_EXPANDER; cfg.expander=&expander; cfg.cs=4;
    assert(session.mount(cfg,&owner));
    assert(session.unmount(&owner));
    std::cout << "SD GPIO/expander mounting, SPI protocol, read/write, errors, ownership and cleanup: PASS\n";
}
