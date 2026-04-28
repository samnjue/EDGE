#pragma once
#include "IAllocator.h"

namespace edge {
    class StackAllocator : public IAllocator {
      public:
        using Marker = size_t;

        StackAllocator(size_t totalSize, void* memory);
        ~StackAllocator() override;

        void *Allocate(size_t size, size_t alignment = alignof(std::max_align_t)) override;

        // Stack allocators don't free arbitrary pointers.
        void Free(void *ptr) override;
        void Reset() override;

        // Stack methods
        Marker GetMarker() const;
        void FreeToMarker(Marker marker);

      private:
        void *m_StartPtr;
        Marker m_Offset;
    };
} // namespace edge