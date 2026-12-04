#include "../src/io/ch422g.h"
#include "../src/touch/gt911/TAMC_GT911.h"
#include <cassert>
#include <thread>
#include <iostream>

int main() {
    Wire = TwoWire{};
    events.clear();
    TwoWire otherBus;
    CH422GExpander chip;
    assert(!chip.digitalWrite(2, true));
    assert(!chip.begin(otherBus, 8, 8));
    assert(!chip.begin(otherBus, -1, 9));
    assert(!chip.begin(otherBus, 8, 9, 0));
    assert(!chip.beginOnBus(otherBus, 0x1000));
    assert(chip.begin(otherBus, 6, 7, 100000, 0x0FFB));
    assert(Wire.transactions.empty());
    assert(events == std::vector<std::string>({"begin:6:7:100000"}));
    assert((otherBus.transactions == std::vector<std::pair<uint8_t, std::vector<uint8_t>>>{
        {0x38, {0xFB}}, {0x23, {0x0F}}, {0x24, {0x01}}}));
    assert(!chip.beginOnBus(otherBus)); // no live reinitialization
    assert(!chip.digitalWrite(12, false));

    auto backlight = GpioPin::expanded(chip, 2);
    auto cs = GpioPin::expanded(chip, 4);
    assert(backlight.output(true));
    assert(cs.output(false));
    assert(otherBus.transactions.back().second[0] == 0xEF);
    assert(events.size() == 1); // IO4 never touched ESP32 GPIO4
    assert(chip.digitalWrite(8, false));
    assert(otherBus.transactions.back().first == 0x23);
    assert(otherBus.transactions.back().second[0] == 0x0E);
    otherBus.failCall = otherBus.calls + 1;
    assert(!backlight.write(false));
    otherBus.failCall = -1;
    assert(cs.write(true));
    assert(otherBus.transactions.back().second[0] == 0xFF); // failed update not committed

    std::thread lcd([&] { for (int i=0; i<100; ++i) assert(backlight.write(i%2)); });
    std::thread card([&] { for (int i=0; i<100; ++i) assert(cs.write(!(i%2))); });
    lcd.join(); card.join();
    assert(otherBus.transactions.back().second[0] == 0xEF);
    assert(GpioPin::gpio(4).output(false));
    assert(events.back() == "gpio:4:0");
    assert(!GpioPin::gpio(-1).output(true));
    assert((!GpioPin{GPIO_EXPANDER, 4, nullptr}.validOutput()));

    // GT911 uses the supplied bus without resetting it or GPIOs.
    otherBus.memory[0x8048]=0x20; otherBus.memory[0x8049]=3;
    otherBus.memory[0x804A]=0xE0; otherBus.memory[0x804B]=1;
    events.clear();
    TAMC_GT911 touch(TAMC_GT911::ResetMode::External, 800, 480, otherBus);
    assert(touch.beginAfterReset());
    assert(Wire.transactions.empty() && events.empty());
    assert(touch.m_savedX == 800 && touch.m_savedY == 480);

    for (int fail=1; fail<=3; ++fail) {
        TwoWire failingBus; failingBus.failCall=fail;
        CH422GExpander failed;
        assert(!failed.beginOnBus(failingBus));
        assert(!failed.isReady() && !failed.digitalWrite(4, false));
        failingBus.failCall=-1;
        assert(failed.beginOnBus(failingBus));
    }
    std::cout << "Generic GPIO/CH422G outputs, isolation, failures, concurrency and GT911 bus: PASS\n";
}
