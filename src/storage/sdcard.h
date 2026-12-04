#pragma once

#include "../widgets/widgetsetup.h"

#if defined(DFK_SD)

#include "sdpolicy.h"
#include "sdconfig.h"

#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace displaywx {
namespace storage {

class SdGuard {
public:
    static constexpr uint32_t kWaitForever = 0xFFFFFFFFu;

    explicit SdGuard(uint32_t timeoutMs = kSdLockTimeoutMs);
    ~SdGuard();

    SdGuard(const SdGuard &) = delete;
    SdGuard &operator=(const SdGuard &) = delete;

    bool ownsLock() const;

private:
    bool m_locked;
};

class SdSession {
public:
    static SdSession &shared();

    bool mount(const SDConfig &config, const void *owner);
    bool unmount(const void *requester);
    bool isMounted() const;
    const void *owner() const;
    fs::FS *filesystem() const;

private:
    friend class SdGuard;

    SdSession();
    bool lock(uint32_t timeoutMs);
    void unlock();
    bool pinsAcceptable(const SDConfig &config) const;
    bool sameConfig(const SDConfig &config) const;
    bool prepareBus(const SDConfig &config);
    void publishCard();
    void concealCard();

    SemaphoreHandle_t m_mutex;
    const void *m_owner;
    SDConfig m_config;
    bool m_mounted;
    bool m_busPrepared;
    fs::FS *m_filesystem;
    bool m_expanderPending; // includes failed mounts whose CS still needs release
    SPIClass *m_preparedSpi;
    int8_t m_preparedSck;
    int8_t m_preparedMiso;
    int8_t m_preparedMosi;
    int8_t m_preparedCs;
};

bool readText(fs::FS &filesystem, const char *path, String &out, size_t maxBytes);
bool readBinary(fs::FS &filesystem, const char *path, uint8_t *buffer, size_t capacity, size_t &bytesRead, size_t offset);
bool writeBytes(fs::FS &filesystem, const char *path, const uint8_t *data, size_t length, bool append);
bool existsRegularFile(fs::FS &filesystem, const char *path);
bool createOneDirectory(fs::FS &filesystem, const char *path);

void legacyReadToSerial(fs::FS *filesystem, const char *path);
void legacyAppendLine(fs::FS *filesystem, const char *path, const char *message);
void legacyWriteText(fs::FS *filesystem, const char *path, const char *message);
void legacyCreateDir(fs::FS *filesystem, const char *path);
void legacyList(fs::FS *filesystem, const char *dirname, uint8_t levels);

} // namespace storage
} // namespace displaywx

#endif
