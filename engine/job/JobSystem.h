#pragma once
#include "Job.h"
#include "WorkStealingQueue.h"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

namespace edge::job {

/*
    The Job System
     - N worker threads where N = hardware concurrency
     - Each worker owns a fixed-capacity lock-free work-stealing queue
     - Overflow jobs go to a global mutex-protected queue (slow path)
     - Main thread and worker threads help execute while waiting
     - Proper OS-level waiting when idle (condition variable) instead of spin/yield
*/
class JobSystem {
  public:
    static bool Initialize();
    static void Shutdown();
    static JobSystem& Get();

    /*
        Submit jobs. All jobs share the same counter.
        The counter must be pre-initialized by the caller (usually to job count).
        This function is thread-safe.
    */
    void KickJobs(Job* jobs, uint32_t count, Counter* counter);

    /*
        Block until counter reaches targetValue.
        The calling thread participates in job execution while waiting.
        This function is thread-safe.
    */
    void WaitForCounter(Counter* counter, int32_t targetValue);

    uint32_t GetWorkerCount() const noexcept { return m_WorkerCount; }

  private:
    JobSystem()
        : m_Workers(nullptr), m_WorkerCount(0), m_GlobalQueueMutex(), m_GlobalQueue(), m_GlobalQueueCount(0),
          m_WakeMutex(), m_WakeCondition(), m_WakeCounter(0), m_Shutdown(false) {}
    ~JobSystem() = default;

    struct Worker {
        std::thread thread;
        WorkStealingQueue* queue;
        std::atomic<bool> running;

        Worker() : queue(nullptr), running(false) {}
    };

    void WorkerLoop(uint32_t workerId);
    Job* GetJob(uint32_t workerId);
    Job* StealFromOther(uint32_t thiefId);

    Worker* m_Workers;
    uint32_t m_WorkerCount;

    /*
        Global overflow queue. Protected by mutex.
        Used only when a local work-stealing queue is full.
    */
    alignas(JOB_CACHE_LINE_SIZE) std::mutex m_GlobalQueueMutex;
    std::vector<Job*> m_GlobalQueue;
    std::atomic<int32_t> m_GlobalQueueCount{0};

    /*
        Condition variable for workers to sleep when idle.
        Notified on KickJobs when work becomes available.
    */
    std::mutex m_WakeMutex;
    std::condition_variable m_WakeCondition;
    std::atomic<uint32_t> m_WakeCounter{0};

    std::atomic<bool> m_Shutdown{false};

    static thread_local uint32_t s_WorkerId;
    static constexpr uint32_t INVALID_WORKER_ID = 0xFFFFFFFF;
};

} // namespace edge::job