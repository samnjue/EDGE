#include "PoolAllocator.h"
#include "../core/Log.h"
#include <algorithm>

namespace edge {
    PoolAllocator::PoolAllocator(size_t totalSize, size_t chunkSize, void* memory) 
        : IAllocator(totalSize), m_ChunkSize(chunkSize), m_StartPtr(memory), m_FreeList(nullptr) {
        
        // Minimum size enforced to accommodate free-list pointers
        if (m_ChunkSize < sizeof(Node)) {
            m_ChunkSize = sizeof(Node);
        }

        // 8 byte alignment to avoid alignment faults
        size_t alignment = 8; 
        m_ChunkSize = (m_ChunkSize + alignment - 1) & ~(alignment - 1);

        if (!m_StartPtr) {
            EDGE_LOG_ERROR("PoolAllocator initialized with null memory block!");
            return;
        }

        Reset(); // Initialize the free list
    }

    PoolAllocator::~PoolAllocator() {
        m_StartPtr = nullptr;
    }

    void* PoolAllocator::Allocate(size_t size, size_t alignment) {
        (void)alignment; // In a basic pool, we assume chunks are pre-aligned

        if (size > m_ChunkSize) {
            EDGE_LOG_ERROR("PoolAllocator: Requested size is larger than chunk size!");
            return nullptr;
        }

        if (m_FreeList == nullptr) {
            EDGE_LOG_ERROR("PoolAllocator: Out of memory");
            return nullptr;
        }

        // Pop the first free block off the free list
        Node* freeBlock = m_FreeList;
        m_FreeList = m_FreeList->next;

        m_UsedMemory += m_ChunkSize;
        m_NumAllocations++;

        return reinterpret_cast<void*>(freeBlock);
    }

    void PoolAllocator::Free(void* ptr) {
        if (!ptr) return;

        // Push the block back onto the front of the free list
        Node* freedBlock = static_cast<Node*>(ptr);
        freedBlock->next = m_FreeList;
        m_FreeList = freedBlock;

        m_UsedMemory -= m_ChunkSize;
        m_NumAllocations--;
    }

    void PoolAllocator::Reset() {
        // Re-link all the chunks together into a clean free list
        const size_t chunks = m_TotalSize / m_ChunkSize;
        
        // Initialize the free list at the start of the memory block
        m_FreeList = static_cast<Node*>(m_StartPtr);

        // Thread the linked list through all the chunks
        Node* current = m_FreeList;
        for (size_t i = 0; i < chunks - 1; ++i) {
            // The next node is located m_ChunkSize bytes ahead
            size_t nextAddress = reinterpret_cast<size_t>(current) + m_ChunkSize;
            current->next = reinterpret_cast<Node*>(nextAddress);
            current = current->next;
        }
        
        // The last node points to null
        current->next = nullptr;

        m_UsedMemory = 0;
        m_NumAllocations = 0;
    }
}