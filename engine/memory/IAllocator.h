#pragma once
#include <cstddef>

namespace edge {
    class IAllocator {
      public:
        IAllocator(size_t totalSize)
            : m_TotalSize(totalSize), m_UsedMemory(0), m_NumAllocations(0) {}
        virtual ~IAllocator() = default;

        // Delete copy constructors
        IAllocator(const IAllocator &) = delete;
        IAllocator &operator=(const IAllocator &) = delete;

        // Core Interface to be used by game systems
        virtual void *Allocate(size_t size, size_t alignment = alignof(std::max_align_t)) = 0;
        virtual void Free(void *ptr) = 0;
        virtual void Reset() = 0;

        // Utility tracking
        size_t GetTotalSize() const {
            return m_TotalSize;
        }
        size_t GetUsedMemory() const {
            return m_UsedMemory;
        }
        size_t GetNumAllocations() const {
            return m_NumAllocations;
        }

      protected:
        size_t m_TotalSize;
        size_t m_UsedMemory;
        size_t m_NumAllocations;
    };
}; // namespace edge