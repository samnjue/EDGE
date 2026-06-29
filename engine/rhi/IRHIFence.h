#pragma once
#include <cstdint>

namespace edge::rhi {

class IRHIFence {
  public:
    virtual ~IRHIFence() = default;
    virtual void Wait(uint64_t timeoutNs = UINT64_MAX) = 0;
    virtual void Reset() = 0;
};

class IRHISemaphore {
  public:
    virtual ~IRHISemaphore() = default;
};

} // namespace edge::rhi