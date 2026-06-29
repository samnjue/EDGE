#pragma once
#include <cstddef>

namespace edge::rhi {

class IRHIBuffer {
  public:
    virtual ~IRHIBuffer() = default;
    virtual void* Map() = 0;
    virtual void Unmap() = 0;
    virtual size_t GetSize() const = 0;
};

} // namespace edge::rhi