#pragma once
#include "IAllocator.h"

namespace edge {
    class LinearAllocator : public IAllocator {
      public:
        LinearAllocator(size_t totalSize, void* memory);
        ~LinearAllocator() override;

        void *Allocate(size_t size, size_t alignment = alignof(std::max_align_t)) override;

        // Doesn't work just satisfies the interface
        void Free(void *ptr) override;

        // Wipes the entire allocator instantly
        void Reset() override;

      private:
        void *m_StartPtr; //Start of block
        size_t m_Offset;  // How far we have bumped the pointer
    };
}; // namespace edge