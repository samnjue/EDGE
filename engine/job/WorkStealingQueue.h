#pragma once
#include "Job.h"
#include <atomic>
#include <vector>

namespace edge::job {

/*
        A fixed-capacity, lock-free work-stealing double-ended queue.
        The capacity is set at construction and never changes eliminating memory reclamation problems - the buffer lives
   for the lifetime of the queue and is freed once at the destructor.

        Algorithm: Chase-Lev Work-Stealing Deque
        Owner thread pushes/pops from the bottom, other threads steal from top.
*/
class WorkStealingQueue {
  public:
    // Capacity must be a power of 2 and will be rounded up if not.
    explicit WorkStealingQueue(size_t capacity);
    ~WorkStealingQueue();

    // Non-copyable, non-movable. Workers own their queues permanently.
    WorkStealingQueue(const WorkStealingQueue&) = delete;
    WorkStealingQueue& operator=(const WorkStealingQueue&) = delete;

    /*
        Returns true if the job was pushed, false if the queue is full.
        Only called by the owner thread.
    */
    [[nodiscard]] bool PushBottom(Job* job) noexcept;

    // Only called by the owner thread
    Job* PopBottom() noexcept;

    // Called by any thread except the owner, lock-free.
    Job* Steal() noexcept;

    size_t capacity() const noexcept { return m_Mask + 1; }

  private:
    Job** m_Buffer = nullptr; // Fixed array of Job pointers
    size_t m_Mask = 0;        // capacity - 1, for bitwise modulo

    // Separated to different cache lines to prevent false sharing between owner (bottom) and stealers (top)
    alignas(JOB_CACHE_LINE_SIZE) std::atomic<size_t> m_Bottom{0};
    alignas(JOB_CACHE_LINE_SIZE) std::atomic<size_t> m_Top{0};
};

} // namespace edge::job