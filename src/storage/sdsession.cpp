#include "sdcard.h"
#if defined(DFK_SD)
#include "expander_sd.h"
#include <esp32-hal-gpio.h>
#include <esp_log.h>

namespace displaywx { namespace storage {
namespace {
const char *kTag = "SdCard";
bool pinInShiftRange(int pin)
{
    return pin >= 0 && pin <= 63;
}

bool pinCanOutput(int pin)
{
    return pinInShiftRange(pin) && digitalPinCanOutput(pin);
}

bool pinCanInput(int pin)
{
    return pinInShiftRange(pin) && digitalPinIsValid(pin);
}

}

SdGuard::SdGuard(uint32_t timeoutMs) : m_locked(SdSession::shared().lock(timeoutMs)) {}

SdGuard::~SdGuard()
{
    if (m_locked)
    {
        SdSession::shared().unlock();
    }
}

bool SdGuard::ownsLock() const
{
    return m_locked;
}

SdSession &SdSession::shared()
{
    static SdSession session;
    return session;
}

SdSession::SdSession()
    : m_mutex(xSemaphoreCreateMutex()), m_owner(nullptr), m_config(), m_mounted(false), m_busPrepared(false), m_filesystem(nullptr), m_expanderPending(false), m_preparedSpi(nullptr), m_preparedSck(-1), m_preparedMiso(-1), m_preparedMosi(-1), m_preparedCs(-1)
{
    if (m_mutex == nullptr)
    {
        ESP_LOGE(kTag, "SD mutex creation failed");
    }
}

bool SdSession::lock(uint32_t timeoutMs)
{
    if (m_mutex == nullptr)
    {
        ESP_LOGE(kTag, "SD mutex unavailable");
        return false;
    }
    const TickType_t ticks = (timeoutMs == SdGuard::kWaitForever) ? portMAX_DELAY : pdMS_TO_TICKS(timeoutMs);
    return xSemaphoreTake(m_mutex, ticks) == pdPASS;
}

void SdSession::unlock()
{
    xSemaphoreGive(m_mutex);
}

bool SdSession::pinsAcceptable(const SDConfig &config) const
{
    if (!config.chipSelect().validOutput())
    {
        ESP_LOGE(kTag, "Invalid SD CS pin: %d", config.cs);
        return false;
    }
    if (!config.initializeSPI)
    {
        return true;
    }
    if (!pinCanOutput(config.sck) || !pinCanInput(config.miso) || !pinCanOutput(config.mosi))
    {
        ESP_LOGE(kTag, "Invalid SD SPI pins sck=%d miso=%d mosi=%d", config.sck, config.miso, config.mosi);
        return false;
    }

    const int8_t pins[] = {config.cs, config.sck, config.miso, config.mosi};
    // Expander IO4 and ESP32 GPIO4 are different physical pins.
    for (size_t first = config.csType == GPIO_EXPANDER ? 1 : 0; first < 4; ++first)
    {
        for (size_t second = first + 1; second < 4; ++second)
        {
            if (pins[first] == pins[second])
            {
                ESP_LOGE(kTag, "SD pins must be distinct");
                return false;
            }
        }
    }
    return true;
}

bool SdSession::sameConfig(const SDConfig &config) const
{
    return m_config.cs == config.cs && m_config.csType == config.csType && m_config.expander == config.expander && m_config.sck == config.sck && m_config.miso == config.miso && m_config.mosi == config.mosi && m_config.spi == config.spi && m_config.frequencyHz == config.frequencyHz && m_config.initializeSPI == config.initializeSPI;
}

bool SdSession::prepareBus(const SDConfig &config)
{
    SPIClass *spi = config.spi;
    const int8_t nativeCs = config.csType == GPIO_DEFAULT ? config.cs : -1;
    if (config.initializeSPI)
    {
        const bool started = spi->bus() != nullptr;
        const bool preparedHere = m_busPrepared && m_preparedSpi == spi && m_preparedSck == config.sck && m_preparedMiso == config.miso && m_preparedMosi == config.mosi && m_preparedCs == nativeCs;
        if (started && !preparedHere)
        {
            ESP_LOGE(kTag, "SPI already started. Refusing to remap; use initializeSPI=false or a free SPIClass.");
            return false;
        }
        if (!started)
        {
            if (!spi->begin(config.sck, config.miso, config.mosi, nativeCs))
            {
                ESP_LOGE(kTag, "SPI.begin failed for SD");
                return false;
            }
            m_busPrepared = true;
            m_preparedSpi = spi;
            m_preparedSck = config.sck;
            m_preparedMiso = config.miso;
            m_preparedMosi = config.mosi;
            m_preparedCs = nativeCs;
        }
    }
    else if (spi->bus() == nullptr)
    {
        ESP_LOGE(kTag, "Shared SPI is not started");
        return false;
    }

    if (config.csType == GPIO_EXPANDER) spi->setHwCs(false);
    return config.chipSelect().output(true);
}

bool SdSession::mount(const SDConfig &config, const void *owner)
{
    if (m_expanderPending && !m_mounted)
    {
        ESP_LOGE(kTag, "Previous SD mount needs CS cleanup. Retry endSD() before startSD().");
        return false;
    }
    if (config.spi == nullptr)
    {
        ESP_LOGE(kTag, "SD SPI instance is null");
        return false;
    }
    if (!frequencyInPolicy(config.frequencyHz))
    {
        ESP_LOGE(kTag, "SD frequency %u Hz rejected. Allowed range is %u to %u Hz.", static_cast<unsigned>(config.frequencyHz), static_cast<unsigned>(kSdMinFrequencyHz), static_cast<unsigned>(kSdMaxFrequencyHz));
        return false;
    }
    if (!pinsAcceptable(config))
    {
        return false;
    }

    if (m_mounted)
    {
        if (m_owner != owner)
        {
            ESP_LOGE(kTag, "SD session belongs to another DisplayWX");
            return false;
        }
        if (sameConfig(config))
        {
            return true;
        }
        ESP_LOGE(kTag, "SD already mounted with another configuration. Call endSD() before startSD().");
        return false;
    }

    if (SD.cardType() != CARD_NONE)
    {
        ESP_LOGE(kTag, "SD is already mounted outside DisplayWX. Keep a single owner.");
        return false;
    }
    if (!prepareBus(config))
    {
        return false;
    }

    m_config = config;
    m_owner = owner;
    bool began = false;
    if (config.csType == GPIO_EXPANDER)
    {
        m_expanderPending = true;
        m_filesystem = beginExpanderSD(config.chipSelect(), *config.spi, config.frequencyHz, kSdMaxOpenFiles);
        began = m_filesystem != nullptr;
    }
    else
    {
        began = SD.begin(static_cast<uint8_t>(config.cs), *config.spi, config.frequencyHz, "/sd", kSdMaxOpenFiles, false) && SD.cardType() != CARD_NONE;
        m_filesystem = began ? &SD : nullptr;
    }
    if (!began)
    {
        ESP_LOGE(kTag, "SD mount failed");
        if (m_expanderPending) m_expanderPending = !endExpanderSD();
        else SD.end();
        concealCard();
        m_filesystem = nullptr;
        m_mounted = false;
        if (!m_expanderPending) { m_owner = nullptr; m_config = SDConfig{}; }
        return false;
    }

    m_config = config;
    m_owner = owner;
    m_mounted = true;
    publishCard();
    ESP_LOGI(kTag, "SD card mounted at %u Hz", static_cast<unsigned>(config.frequencyHz));
    return true;
}

bool SdSession::unmount(const void *requester)
{
    if (!m_mounted && !m_expanderPending)
    {
        concealCard();
        m_owner = nullptr;
        m_config = SDConfig{};
        return true;
    }
    if (m_owner != requester)
    {
        ESP_LOGE(kTag, "This DisplayWX does not own the SD session");
        return false;
    }

    if (m_expanderPending)
    {
        if (!endExpanderSD()) return false;
        m_expanderPending = false;
    }
    else SD.end();
    concealCard();
    m_filesystem = nullptr;
    m_mounted = false;
    m_owner = nullptr;
    m_config = SDConfig{};
    return true;
}

bool SdSession::isMounted() const
{
    return m_mounted;
}

const void *SdSession::owner() const
{
    return m_owner;
}

fs::FS *SdSession::filesystem() const
{
    if (!m_mounted)
    {
        return nullptr;
    }
    return m_filesystem;
}

} }
#endif
