#pragma once
#include "Arduino.h"
#include <memory>
namespace fs {
class FSImpl {
public:
    const char *path = nullptr;
    void mountpoint(const char *p) { path = p; }
};
using FSImplPtr = std::shared_ptr<FSImpl>;
class FS {
public:
    explicit FS(FSImplPtr impl) : _impl(impl) {}
    const char *mountpoint() const { return _impl->path; }
protected:
    FSImplPtr _impl;
};
}
