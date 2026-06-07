#include "WorkStealingQueue.h"
#include "../core/Log.h"

namespace edge::job {

WorkStealingQueue::WorkStealingQueue(size_t capacity) {
    size_t cap = 1;
    while (cap < capacity)
        cap <<= 1;
    m_Mask = cap - 1;

    m_Buffer = new Job*[cap];
    for (size_t i = 0; i < cap; ++i) {
        m_Buffer[i] = nullptr;
    }
}

WorkStealingQueue::~WorkStealingQueue() {
    delete[] m_Buffer;
    m_Buffer = nullptr;
    m_Mask = 0;
}

bool WorkStealingQueue::PushBottom(Job* job) noexcept {
    const size_t bottom = m_Bottom.load(std::memory_order_seq_cst);
    const size_t top = m_Top.load(std::memory_order_seq_cst);

    if ((bottom - top) >= (m_Mask + 1)) { return false; }

    m_Buffer[bottom & m_Mask] = job;
    std::atomic_thread_fence(std::memory_order_seq_cst);
    m_Bottom.store(bottom + 1, std::memory_order_seq_cst);
    return true;
}

Job* WorkStealingQueue::PopBottom() noexcept {
    size_t bottom = m_Bottom.load(std::memory_order_seq_cst);
    if (bottom == 0) return nullptr;

    bottom -= 1;
    m_Bottom.store(bottom, std::memory_order_seq_cst);
    std::atomic_thread_fence(std::memory_order_seq_cst);

    size_t top = m_Top.load(std::memory_order_seq_cst);

    if (top <= bottom) {
        Job* job = m_Buffer[bottom & m_Mask];

        if (top == bottom) {
            if (!m_Top.compare_exchange_strong(top, top + 1, std::memory_order_seq_cst, std::memory_order_seq_cst)) {
                m_Bottom.store(bottom + 1, std::memory_order_seq_cst);
                return nullptr;
            }
            m_Bottom.store(bottom + 1, std::memory_order_seq_cst);
        }

        m_Buffer[bottom & m_Mask] = nullptr;
        return job;
    } else {
        m_Bottom.store(bottom + 1, std::memory_order_seq_cst);
        return nullptr;
    }
}

Job* WorkStealingQueue::Steal() noexcept {
    while (true) {
        size_t top = m_Top.load(std::memory_order_seq_cst);
        std::atomic_thread_fence(std::memory_order_seq_cst);
        const size_t bottom = m_Bottom.load(std::memory_order_seq_cst);

        if (top >= bottom) { return nullptr; }

        Job* job = m_Buffer[top & m_Mask];

        if (m_Top.compare_exchange_weak(top, top + 1, std::memory_order_seq_cst, std::memory_order_seq_cst)) {
            if (job == nullptr) { continue; }
            return job;
        }
    }
}

} // namespace edge::job