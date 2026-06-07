#include "JobSystem.h"
#include "../core/Log.h"
#include <algorithm>
#include <chrono>
#include <random>
#include <string>

namespace edge::job {

thread_local uint32_t JobSystem::s_WorkerId = JobSystem::INVALID_WORKER_ID;

bool JobSystem::Initialize() {
    auto& instance = Get();

    const uint32_t numWorkers = std::max(1u, std::thread::hardware_concurrency());
    instance.m_WorkerCount = numWorkers;
    instance.m_Shutdown.store(false, std::memory_order_relaxed);
    instance.m_WakeCounter.store(0, std::memory_order_relaxed);
    instance.m_GlobalQueueCount.store(0, std::memory_order_relaxed);

    instance.m_Workers = new Worker[numWorkers];

    for (uint32_t i = 0; i < numWorkers; i++) {
        instance.m_Workers[i].queue = new WorkStealingQueue(8192);
        instance.m_Workers[i].running.store(true, std::memory_order_relaxed);
        instance.m_Workers[i].thread = std::thread(&JobSystem::WorkerLoop, &instance, i);
    }

    EDGE_LOG_INFO("JobSystem: Initialized with " + std::to_string(numWorkers) + " workers.");
    return true;
}

void JobSystem::Shutdown() {
    auto& instance = Get();

    instance.m_Shutdown.store(true, std::memory_order_release);

    {
        std::lock_guard<std::mutex> lock(instance.m_WakeMutex);
        instance.m_WakeCounter.fetch_add(1, std::memory_order_relaxed);
    }
    instance.m_WakeCondition.notify_all();

    for (uint32_t i = 0; i < instance.m_WorkerCount; i++) {
        instance.m_Workers[i].running.store(false, std::memory_order_release);
        if (instance.m_Workers[i].thread.joinable()) { instance.m_Workers[i].thread.join(); }
        delete instance.m_Workers[i].queue;
    }

    delete[] instance.m_Workers;
    instance.m_Workers = nullptr;
    instance.m_WorkerCount = 0;

    EDGE_LOG_INFO("JobSystem: Shutdown complete.");
}

JobSystem& JobSystem::Get() {
    static JobSystem instance;
    return instance;
}

void JobSystem::KickJobs(Job* jobs, uint32_t count, Counter* counter) {
    if (count == 0 || !counter) return;

    uint32_t callerWorkerId = s_WorkerId;
    uint32_t globalPushCount = 0;

    if (callerWorkerId != INVALID_WORKER_ID && callerWorkerId < m_WorkerCount) {
        for (uint32_t i = 0; i < count; ++i) {
            Job* job = &jobs[i];
            job->counter = counter;

            if (!m_Workers[callerWorkerId].queue->PushBottom(job)) {
                std::lock_guard<std::mutex> lock(m_GlobalQueueMutex);
                for (uint32_t j = i; j < count; ++j) {
                    jobs[j].counter = counter;
                    m_GlobalQueue.push_back(&jobs[j]);
                    globalPushCount++;
                }
                break;
            }
        }
    } else {
        std::lock_guard<std::mutex> lock(m_GlobalQueueMutex);

        for (uint32_t i = 0; i < count; ++i) {
            jobs[i].counter = counter;
            m_GlobalQueue.push_back(&jobs[i]);
            globalPushCount++;
        }

        if (globalPushCount > 0) { m_GlobalQueueCount.fetch_add(globalPushCount, std::memory_order_release); }
    }

    

    {
        std::lock_guard<std::mutex> lock(m_WakeMutex);
        m_WakeCounter.fetch_add(1, std::memory_order_relaxed);
    }
    m_WakeCondition.notify_all();
}

void JobSystem::WaitForCounter(Counter* counter, int32_t targetValue) {
    if (!counter) return;

    uint32_t spinCount = 0;
    int32_t lastSeen = counter->Load();
    uint32_t workerId = s_WorkerId;

    while (counter->Load() > targetValue) {
        Job* job = nullptr;

        if (workerId != INVALID_WORKER_ID && workerId < m_WorkerCount) { job = m_Workers[workerId].queue->PopBottom(); }

        if (!job) { job = StealFromOther(workerId); }

        if (!job && m_GlobalQueueCount.load(std::memory_order_acquire) > 0) {
            std::lock_guard<std::mutex> lock(m_GlobalQueueMutex);
            if (!m_GlobalQueue.empty()) {
                job = m_GlobalQueue.back();
                m_GlobalQueue.pop_back();
                m_GlobalQueueCount.fetch_sub(1, std::memory_order_release);
            }
        }

        if (job && job->function) {
            job->function(job, job->data);
            if (job->counter) { job->counter->Decrement(); }

            if (counter->Load() <= targetValue) { return; }

            spinCount = 0;
            continue;
        }

        std::this_thread::yield();

        if (++spinCount >= 100000) {
            int32_t current = counter->Load();
            if (current == lastSeen) {
                EDGE_LOG_WARN("WaitForCounter: STUCK at " + std::to_string(current) + " (target " +
                              std::to_string(targetValue) + "). Workers may be asleep.");
            }
            lastSeen = current;
            spinCount = 0;
        }
    }
}

Job* JobSystem::GetJob(uint32_t workerId) {
    if (workerId < m_WorkerCount) {
        Job* job = m_Workers[workerId].queue->PopBottom();
        if (job) return job;
    }

    Job* job = StealFromOther(workerId);
    if (job) return job;

    if (m_GlobalQueueCount.load(std::memory_order_acquire) > 0) {
        std::lock_guard<std::mutex> lock(m_GlobalQueueMutex);
        if (!m_GlobalQueue.empty()) {
            job = m_GlobalQueue.back();
            m_GlobalQueue.pop_back();
            m_GlobalQueueCount.fetch_sub(1, std::memory_order_release);
            return job;
        }
    }

    return nullptr;
}

Job* JobSystem::StealFromOther(uint32_t thiefId) {
    if (m_WorkerCount <= 1) return nullptr;

    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<uint32_t> dist(0, m_WorkerCount - 1);

    uint32_t startIdx = dist(rng);

    for (uint32_t i = 0; i < m_WorkerCount; ++i) {
        uint32_t targetIdx = (startIdx + i) % m_WorkerCount;
        if (targetIdx == thiefId) continue;

        Job* job = m_Workers[targetIdx].queue->Steal();
        if (job) return job;
    }

    return nullptr;
}

void JobSystem::WorkerLoop(uint32_t workerId) {
    s_WorkerId = workerId;

    while (!m_Shutdown.load(std::memory_order_acquire)) {
        Job* job = GetJob(workerId);

        if (job && job->function) {
            job->function(job, job->data);
            if (job->counter) { job->counter->Decrement(); }
            continue;
        }

        std::unique_lock<std::mutex> lock(m_WakeMutex);
        const uint32_t currentWake = m_WakeCounter.load(std::memory_order_relaxed);

        job = GetJob(workerId);
        if (job) {
            lock.unlock();
            if (job->function) {
                job->function(job, job->data);
                if (job->counter) { job->counter->Decrement(); }
            }
            continue;
        }

        m_WakeCondition.wait_for(lock, std::chrono::milliseconds(1), [this, currentWake]() {
            if (m_Shutdown.load(std::memory_order_acquire)) { return true; }
            if (m_WakeCounter.load(std::memory_order_relaxed) != currentWake) { return true; }
            return m_GlobalQueueCount.load(std::memory_order_acquire) > 0;
        });
    }
}

} // namespace edge::job