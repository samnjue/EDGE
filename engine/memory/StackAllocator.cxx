#include "StackAllocator.h"
#include "../core/Log.h"
#include <cstdlib>

namespace edge {
    StackAllocator::StackAllocator(size_t totalSize, void* memory)
        : IAllocator(totalSize), m_StartPtr(memory), m_Offset(0) {

        if (!m_StartPtr) {
            EDGE_LOG_ERROR("StackAllocator initialized with null memory block!");
        }
    }

    StackAllocator::~StackAllocator() {
        m_StartPtr = nullptr;
    }

    void *StackAllocator::Allocate(size_t size, size_t alignment) {
        if (!m_StartPtr)
            return nullptr;

        size_t currentAddress = reinterpret_cast<size_t>(m_StartPtr) + m_Offset;
        size_t alignedAddress = (currentAddress + alignment - 1) & ~(alignment - 1);
        size_t padding = alignedAddress - currentAddress;

        if (m_Offset + padding + size > m_TotalSize) {
            EDGE_LOG_ERROR("StackAllocator OUT OF MEMORY!");
            return nullptr;
        }

        m_Offset += padding + size;
        m_UsedMemory = m_Offset;
        m_NumAllocations++; // Tracking pushes here

        return reinterpret_cast<void *>(alignedAddress);
    }

    void StackAllocator::Free(void *ptr) {
        (void)ptr;
    }

    void StackAllocator::Reset() {
        m_Offset = 0;
        m_UsedMemory = 0;
        m_NumAllocations = 0;
    }

    StackAllocator::Marker StackAllocator::GetMarker() const {
        return m_Offset;
    }

    void StackAllocator::FreeToMarker(Marker marker) {
        if (marker > m_Offset) {
            EDGE_LOG_WARN("StackAllocator: Attempted to free to a marker ahead of current offset");
            return;
        }

        m_Offset = marker;
        m_UsedMemory = m_Offset;
    }
} // namespace edge