#include "../engine/Core.h"
#include "../engine/core/Log.h"
#include "../engine/job/Job.h"
#include "../engine/job/JobSystem.h"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>

using namespace edge;
using namespace edge::job;

/*
        1. BASIC COUNTER INTEGRITY
        Submit n jobs each incrementing an atomic & verifying the sum
*/
void static Test_CounterIntegrity() {
    constexpr uint32_t NUM_JOBS = 10000;
    std::atomic<int> sum{0};
    Counter counter;

    auto jobs = std::make_unique<Job[]>(NUM_JOBS);
    for (uint32_t i = 0; i < NUM_JOBS; ++i) {
        jobs[i].function = [](Job*, const void* data) {
            auto* s = static_cast<std::atomic<int>*>(const_cast<void*>(data));
            s->fetch_add(1, std::memory_order_relaxed);
        };
        jobs[i].data = &sum;
    }

    counter.Reset(static_cast<int32_t>(NUM_JOBS));
    JobSystem::Get().KickJobs(jobs.get(), NUM_JOBS, &counter);
    JobSystem::Get().WaitForCounter(&counter, 0);

    assert(sum.load() == NUM_JOBS);
    EDGE_LOG_INFO("Test_CounterIntegrity: PASSED (" + std::to_string(sum.load()) + " / " + std::to_string(NUM_JOBS) +
                  ")");
}

/*
    2. DEPENDENCY ORDERING
    Job A writes a value and Job B reads it. B depends on A via counter.
    Wrong memory ordering results in B reading stale data.
*/
void static Test_DependencyOrdering() {
    alignas(64) std::atomic<int> sharedValue{0};
    Counter counterA;
    Counter counterB;

    // Job A: write 42
    Job jobA;
    jobA.function = [](Job* job, const void* data) {
        auto* val = static_cast<std::atomic<int>*>(const_cast<void*>(data));
        val->store(42, std::memory_order_release);
    };
    jobA.data = &sharedValue;

    // Job B: verify 42
    Job jobB;
    jobB.function = [](Job*, const void* data) {
        auto* val = static_cast<std::atomic<int>*>(const_cast<void*>(data));
        int v = val->load(std::memory_order_acquire);
        assert(v == 42);
        (void)v;
    };
    jobB.data = &sharedValue;

    // Submit A first, wait, then submit B
    counterA.Reset(1);
    JobSystem::Get().KickJobs(&jobA, 1, &counterA);
    JobSystem::Get().WaitForCounter(&counterA, 0);

    counterB.Reset(1);
    JobSystem::Get().KickJobs(&jobB, 1, &counterB);
    JobSystem::Get().WaitForCounter(&counterB, 0);

    EDGE_LOG_INFO("Test_DependencyOrdering: PASSED");
}

/*
        3. STRESS TEST - 100K jobs/frame
        Runs for multiple frames to catch intermittent deadlocks
*/
void static Test_Stress100K() {
    constexpr uint32_t JOBS_PER_FRAME = 100000;
    constexpr uint32_t FRAMES = 10;
    constexpr uint32_t CHUNK_SIZE = 1000;

    uint32_t completedFrames = 0;
    auto start = std::chrono::high_resolution_clock::now();

    for (uint32_t frame = 0; frame < FRAMES; ++frame) {
        Counter counter;
        std::atomic<uint32_t> frameSum{0};

        auto jobPool = std::make_unique<Job[]>(JOBS_PER_FRAME);

        for (uint32_t i = 0; i < JOBS_PER_FRAME; ++i) {
            jobPool[i].function = [](Job* job, const void* data) {
                auto* sum = static_cast<std::atomic<uint32_t>*>(const_cast<void*>(data));
                sum->fetch_add(1, std::memory_order_relaxed);
            };
            jobPool[i].data = &frameSum;
            jobPool[i].counter = nullptr;
        }

        counter.Reset(static_cast<int32_t>(JOBS_PER_FRAME));

        for (uint32_t offset = 0; offset < JOBS_PER_FRAME; offset += CHUNK_SIZE) {
            uint32_t count = std::min(CHUNK_SIZE, JOBS_PER_FRAME - offset);
            JobSystem::Get().KickJobs(&jobPool[offset], count, &counter);
        }

        JobSystem::Get().WaitForCounter(&counter, 0);

        assert(frameSum.load() == JOBS_PER_FRAME);
        completedFrames++;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    EDGE_LOG_INFO("Test_Stress100K: PASSED — " + std::to_string(completedFrames) + " frames, " +
                  std::to_string(FRAMES * JOBS_PER_FRAME) + " total jobs in " + std::to_string(ms) + " ms");
}

/*
    4. PERFOMANCE SCALING
    Compare sequnetial vs parallel excutions for the milestone
*/
void static Test_PerformanceScaling() {
    constexpr uint32_t NUM_JOBS = 50000;

    // Compute-heavy work: iterate a loop to burn CPU
    auto heavyWork = [](Job*, const void*) {
        volatile double result = 0.0;
        for (int i = 0; i < 10000; ++i) {
            result += static_cast<double>(i) * 0.0001;
        }
        (void)result;
    };

    // Sequential baseline
    auto seqJobs = std::make_unique<Job[]>(NUM_JOBS);
    for (uint32_t i = 0; i < NUM_JOBS; ++i) {
        seqJobs[i].function = heavyWork;
        seqJobs[i].data = nullptr;
    }

    auto seqStart = std::chrono::high_resolution_clock::now();
    for (uint32_t i = 0; i < NUM_JOBS; ++i) {
        seqJobs[i].function(&seqJobs[i], nullptr);
    }
    auto seqEnd = std::chrono::high_resolution_clock::now();
    auto seqMs = std::chrono::duration_cast<std::chrono::milliseconds>(seqEnd - seqStart).count();

    // Parallel execution
    Counter counter;
    counter.Reset(static_cast<int32_t>(NUM_JOBS));

    auto parJobs = std::make_unique<Job[]>(NUM_JOBS);
    for (uint32_t i = 0; i < NUM_JOBS; ++i) {
        parJobs[i].function = heavyWork;
        parJobs[i].data = nullptr;
    }

    auto parStart = std::chrono::high_resolution_clock::now();
    JobSystem::Get().KickJobs(parJobs.get(), NUM_JOBS, &counter);
    JobSystem::Get().WaitForCounter(&counter, 0);
    auto parEnd = std::chrono::high_resolution_clock::now();
    auto parMs = std::chrono::duration_cast<std::chrono::milliseconds>(parEnd - parStart).count();

    double speedup = static_cast<double>(seqMs) / static_cast<double>(parMs > 0 ? parMs : 1);

    EDGE_LOG_INFO("Test_PerformanceScaling: Sequential = " + std::to_string(seqMs) +
                  " ms, Parallel = " + std::to_string(parMs) + " ms, Speedup = " + std::to_string(speedup) + "x");

    // Milestone Check
    assert(speedup > 1.2); // At least 20% faster (conservative for 4 cores)
}

// MAIN
int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (!edge::InitializeEDGE()) {
        std::cerr << "Failed to initialize EDGE." << std::endl;
        return 1;
    }

    EDGE_LOG_INFO("========== JOB SYSTEM VERIFICATION ==========");

    Test_CounterIntegrity();
    Test_DependencyOrdering();
    Test_Stress100K();
    Test_PerformanceScaling();

    EDGE_LOG_INFO("========== ALL TESTS PASSED ==========");

    edge::ShutdownEDGE();
    return 0;
}