#include "MemoryManager.h"
#include "../core/Log.h"
#include <iomanip>
#include <sstream>
#include <cstdlib>

namespace edge {
    size_t MemoryManager::s_GlobalBudget = 0;
    size_t MemoryManager::s_TotalAllocated = 0;

    // Master Block trackers
    void *MemoryManager::s_GlobalMemory = nullptr;
    size_t MemoryManager::s_GlobalOffset = 0;

    std::unordered_map<std::string, size_t> MemoryManager::s_SystemAllocations;
    std::vector<std::unique_ptr<IAllocator>> MemoryManager::s_Allocators;

    bool MemoryManager::Initialize(size_t globalBudget) {
        s_GlobalBudget = globalBudget;
        s_TotalAllocated = 0;
        s_GlobalOffset = 0;

        // ONLY OS MEMORY ALLOCATION
        s_GlobalMemory = std::malloc(s_GlobalBudget);
        if (!s_GlobalMemory) {
            EDGE_LOG_ERROR("FATAL: MemoryManager failed to allocate the global memory block!");
            return false;
        }

        EDGE_LOG_INFO(
            "MemoryManager initialized with Global Budget: " + std::to_string(globalBudget) +
            " bytes (" + std::to_string(globalBudget / (1024 * 1024)) + " MB)");
        return true;
    }

    void MemoryManager::Shutdown() {
        PrintMemoryStats();
        s_Allocators.clear(); // deletes allocator objects but does not free their memory

       // THE ONLY OS FREE
        if (s_GlobalMemory) {
            std::free(s_GlobalMemory);
            s_GlobalMemory = nullptr;
        }

        EDGE_LOG_INFO("MemoryManager shutdown.");
    }

    void* MemoryManager::AllocateBlock(std::string_view systemName, size_t size, size_t alignment) {
        if (!s_GlobalMemory)
            return nullptr;

        size_t currentAddress = reinterpret_cast<size_t>(s_GlobalMemory) + s_GlobalOffset;
        size_t alignedAddress = (currentAddress + alignment - 1) & ~(alignment - 1);
        size_t padding = alignedAddress - currentAddress;

        if (s_GlobalOffset + padding + size > s_GlobalBudget) {
            EDGE_LOG_ERROR("OUT OF GLOBAL MEMORY! System '" + std::string(systemName) +
                           "' tried to allocate " + std::to_string(size) + " bytes.");
            return nullptr;
        }

        // Pointer bump the master block
        s_GlobalOffset += padding + size;

        // Track the actual footprint (including padding)
        s_TotalAllocated = s_GlobalOffset;
        s_SystemAllocations[std::string(systemName)] += (padding + size);

        return reinterpret_cast<void *>(alignedAddress);
    }

    LinearAllocator *MemoryManager::CreateLinearAllocator(std::string_view systemName,
                                                          size_t size) {
        void *block = AllocateBlock(systemName, size);
        if (!block)
            return nullptr;

        auto allocator = std::make_unique<LinearAllocator>(size, block);
        LinearAllocator *ptr = allocator.get();
        s_Allocators.push_back(std::move(allocator));
        return ptr;
    }

    PoolAllocator *MemoryManager::CreatePoolAllocator(std::string_view systemName, size_t totalSize,
                                                      size_t chunkSize) {
        void *block = AllocateBlock(systemName, totalSize);
        if (!block)
            return nullptr;

        auto allocator = std::make_unique<PoolAllocator>(totalSize, chunkSize, block);
        PoolAllocator *ptr = allocator.get();
        s_Allocators.push_back(std::move(allocator));
        return ptr;
    }

    StackAllocator *MemoryManager::CreateStackAllocator(std::string_view systemName, size_t size) {
        void *block = AllocateBlock(systemName, size);
        if (!block)
            return nullptr;

        auto allocator = std::make_unique<StackAllocator>(size, block);
        StackAllocator *ptr = allocator.get();
        s_Allocators.push_back(std::move(allocator));
        return ptr;
    }

    void MemoryManager::PrintMemoryStats() {
        EDGE_LOG_INFO("--- ENGINE MEMORY REPORT ---");
        EDGE_LOG_INFO("Budget: " + std::to_string(s_GlobalBudget) + " bytes | " +
                      "Used: " + std::to_string(s_TotalAllocated) + " bytes");

        for (const auto &[system, size] : s_SystemAllocations) {
            std::ostringstream ss;
            ss << "- " << system << ": " << size << " bytes (" << std::fixed << std::setprecision(2)
               << (float)size / (1024 * 1024) << " MB)";
            EDGE_LOG_INFO(ss.str());
        }
        EDGE_LOG_INFO("----------------------------");
    }
} // namespace edge