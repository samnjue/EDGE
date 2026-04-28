#pragma once
#include "IAllocator.h"

namespace edge {
    class PoolAllocator : public IAllocator {
      public:
        // Total pool size and size of each chunk
        PoolAllocator(size_t totalSize, size_t chunkSize, void* memory);
        ~PoolAllocator() override;

        void *Allocate(size_t size, size_t alignment = alignof(std::max_align_t)) override;
        void Free(void *ptr) override;
        void Reset() override;

      private:
        // Treat free blocks as Nodes here to link them into the free list.
        struct Node {
            Node *next;
        };

        size_t m_ChunkSize;
        void *m_StartPtr;
        Node *m_FreeList;
    };
}; // namespace edge