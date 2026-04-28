#pragma once
#include "LinearAllocator.h"
#include "../core/Log.h"

namespace edge {
    LinearAllocator::LinearAllocator(size_t totalSize, void *memory)
        : IAllocator(totalSize), m_StartPtr(memory), m_Offset(0) {

        if (!m_StartPtr) {
            EDGE_LOG_ERROR("LinearAllocator initialized with null memory block!");
        }
    }

    LinearAllocator::~LinearAllocator() {
        m_StartPtr = nullptr;
    }

    void *LinearAllocator::Allocate(size_t size, size_t alignment) {
        if (!m_StartPtr)
            return nullptr;

        // 1. Calculate the current unaligned address based on our offset
        size_t currentAddress = reinterpret_cast<size_t>(m_StartPtr) + m_Offset;

        // 2. Do the math to find the next aligned address
        size_t alignedAddress = (currentAddress + alignment - 1) & ~(alignment - 1);

        // 3. Calculate the padding size
        size_t padding = alignedAddress - currentAddress;

        // 4. Check whether the arena has memory
        if (m_Offset + padding + size > m_TotalSize) {
            EDGE_LOG_ERROR("LinearAllocator OUT OF MEMORY");
            return nullptr;
        }

        // 5.Pointer Bump
        m_Offset += padding + size;
        m_UsedMemory = m_Offset;
        m_NumAllocations++;

        // 6. Return the aligned memory block to the user
        return reinterpret_cast<void *>(alignedAddress);
    }

    void LinearAllocator::Free(void *ptr) {
        (void)ptr;
    }

    void LinearAllocator::Reset() {
        m_Offset = 0;
        m_UsedMemory = 0;
        m_NumAllocations = 0;
    }
}; // namespace edge