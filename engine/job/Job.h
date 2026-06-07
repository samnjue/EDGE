// engine/job/Job.h
#pragma once
#include <atomic>
#include <cstdint>
#include <type_traits>

namespace edge::job {

// A Job must fit exactly in one cache line to prevent false sharing.
// 64 bytes is standard on x86_64 and ARM64.
constexpr size_t JOB_CACHE_LINE_SIZE = 64;

// Forward declaration
struct Counter;

// Job function signature.
// The job pointer gives access to inlineData. The data pointer is user payload.
using JobFunction = void (*)(class Job* job, const void* data);

// Counter tracks completion of a job batch.
// Uses acquire-release semantics to establish happens-before between
// job execution and the waiting thread.
struct alignas(JOB_CACHE_LINE_SIZE) Counter {
    std::atomic<int32_t> value{0};

    void Reset(int32_t initial) noexcept { value.store(initial, std::memory_order_relaxed); }

    int32_t Load() const noexcept { return value.load(std::memory_order_acquire); }

    void Decrement() noexcept { value.fetch_sub(1, std::memory_order_release); }
};

// A single unit of work. Exactly 64 bytes.
// The owner thread writes to it, then a worker thread reads and executes it.
// Because it's cache-line aligned, two adjacent Jobs never cause false sharing.
class alignas(JOB_CACHE_LINE_SIZE) Job {
  public:
    JobFunction function = nullptr;
    const void* data = nullptr;
    Counter* counter = nullptr;

    // 48 bytes of inline storage for small payloads.
    // Systems can use StoreData<T>() to pack parameters without an allocation.
    alignas(16) uint8_t inlineData[JOB_CACHE_LINE_SIZE - sizeof(JobFunction) - sizeof(void*) - sizeof(void*) - 8] = {};

    template <typename T> T* StoreData(const T& value) noexcept {
        static_assert(std::is_trivially_copyable_v<T>, "Job inline data must be trivially copyable");
        static_assert(sizeof(T) <= sizeof(inlineData), "Job data too large for inline storage");
        T* ptr = reinterpret_cast<T*>(inlineData);
        *ptr = value;
        data = ptr;
        return ptr;
    }
};

static_assert(sizeof(Job) == JOB_CACHE_LINE_SIZE, "Job size must equal cache line size");
static_assert(alignof(Job) == JOB_CACHE_LINE_SIZE, "Job alignment must equal cache line size");
static_assert(alignof(Job) >= 16 && offsetof(Job, inlineData) % 16 == 0,
              "inlineData must be 16-byte aligned for SIMD payloads");

} // namespace edge::job