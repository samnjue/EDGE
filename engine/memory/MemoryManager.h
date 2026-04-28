#pragma once
#include "LinearAllocator.h"
#include "PoolAllocator.h"
#include "StackAllocator.h"
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace edge {
    class IAllocator;

    class MemoryManager {
      public:
        // Initialize the global memory budget
        static bool Initialize(size_t globalBudget);
        static void Shutdown();

        // Subsystems call these to get their share of memory
        static LinearAllocator *CreateLinearAllocator(std::string_view systemName, size_t size);
        static PoolAllocator *CreatePoolAllocator(std::string_view systemName, size_t totalSize,
                                                  size_t chunkSize);
        static StackAllocator *CreateStackAllocator(std::string_view systemName, size_t size);

        // Debugging
        static void PrintMemoryStats();

      private:
          // Returns a pointer to the master memory block
        static void* AllocateBlock(std::string_view systemName, size_t size, size_t alignment = 16);

        static size_t s_GlobalBudget;
        static size_t s_TotalAllocated;

        // The Master Block
        static void *s_GlobalMemory;
        static size_t s_GlobalOffset;

        // Track allocations per system
        static std::unordered_map<std::string, size_t> s_SystemAllocations;

        // Keep track of the allocators for cleanup
        static std::vector<std::unique_ptr<IAllocator>> s_Allocators;
    };
} // namespace edge