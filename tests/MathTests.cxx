#include "../engine/math/Mat4.h"
#include "../engine/math/Quaternion.h"
#include "../engine/math/Vec4.h"
#include <chrono>
#include <cmath>
#include <iostream>

using namespace edge::math;

// Test counters
static int g_TotalTests = 0;
static int g_PassedTests = 0;

#define EXPECT_NEAR(actual, expected, epsilon)                                                                         \
    do {                                                                                                               \
        g_TotalTests++;                                                                                                \
        if (std::abs((actual) - (expected)) <= (epsilon)) {                                                            \
            g_PassedTests++;                                                                                           \
        } else {                                                                                                       \
            std::cerr << "FAIL: " << #actual << " (" << (actual) << ") != expected (" << (expected) << ") at line "    \
                      << __LINE__ << "\n";                                                                             \
        }                                                                                                              \
    } while (0)

// Scalar reference type for benchmarking
struct ScalarVec4 {
    float x, y, z, w;
    ScalarVec4 operator+(const ScalarVec4& rhs) const { return {x + rhs.x, y + rhs.y, z + rhs.z, w + rhs.w}; }
    ScalarVec4 operator*(const ScalarVec4& rhs) const { return {x * rhs.x, y * rhs.y, z * rhs.z, w * rhs.w}; }
};

// Unit Tests
static void RunUnitTests() {
    std::cout << "[Running Unit Tests...]\n";

    // 1. Vec4 Dot Product
    Vec4 v1(1.0f, 2.0f, 3.0f, 4.0f);
    Vec4 v2(5.0f, 6.0f, 7.0f, 8.0f);
    float dotResult = Vec4::Dot(v1, v2);
    // 1*5 + 2*6 + 3*7 + 4*8 = 70
    EXPECT_NEAR(dotResult, 70.0f, 1e-5f);

    // 2. Quaternion 90° Z-axis rotation
    // (1,0,0) rotated 90° around Z → (0,1,0)
    Vec3 axis(0.0f, 0.0f, 1.0f);
    float pi_half = 1.570796326f;
    Quaternion q = Quaternion::FromAxisAngle(axis, pi_half);
    Vec3 rotated = q.RotateVector(Vec3(1.0f, 0.0f, 0.0f));

    EXPECT_NEAR(rotated.x, 0.0f, 1e-5f);
    EXPECT_NEAR(rotated.y, 1.0f, 1e-5f);
    EXPECT_NEAR(rotated.z, 0.0f, 1e-5f);

    // 3. Mat4 identity transform
    Mat4 id = Mat4::Identity();
    Vec4 transformed = id.Transform(Vec4(2.5f, -1.0f, 5.0f, 1.0f));

    EXPECT_NEAR(transformed.x, 2.5f, 1e-5f);
    EXPECT_NEAR(transformed.y, -1.0f, 1e-5f);
    EXPECT_NEAR(transformed.z, 5.0f, 1e-5f);
    EXPECT_NEAR(transformed.w, 1.0f, 1e-5f);

    std::cout << "Unit Tests Finished: " << g_PassedTests << "/" << g_TotalTests << " passed.\n\n";
}

// Micro Benchmarks
static void RunSIMDBenchmark() {
    std::cout << "[Running Performance Benchmarks (10,000,000 iterations)...]\n";
    const int iterations = 10000000;

    // SCALAR BENCHMARK
    ScalarVec4 scalarAcc = {0.0f, 0.0f, 0.0f, 0.0f};
    ScalarVec4 s_a = {1.01f, 1.02f, 1.03f, 1.04f};
    ScalarVec4 s_b = {1.000001f, 1.000001f, 1.000001f, 1.000001f};

    auto startScalar = std::chrono::high_resolution_clock::now();
#pragma loop(no_vector)
    for (int i = 0; i < iterations; ++i) {
        s_a = s_a * s_b;             // Loop-carried dependency 1
        scalarAcc = scalarAcc + s_a; // Loop-carried dependency 2
    }
    auto endScalar = std::chrono::high_resolution_clock::now();

    // SIMD BENCHMARK
    Vec4 simdAcc(0.0f, 0.0f, 0.0f, 0.0f);
    Vec4 v_a(1.01f, 1.02f, 1.03f, 1.04f);
    Vec4 v_b(1.000001f, 1.000001f, 1.000001f, 1.000001f);

    auto startSIMD = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; ++i) {
        v_a = v_a * v_b;         // Loop-carried dependency 1
        simdAcc = simdAcc + v_a; // Loop-carried dependency 2
    }
    auto endSIMD = std::chrono::high_resolution_clock::now();

    // Print accumulators to prevent dead-code elimination
    std::cout << "Scalar accumulator: " << scalarAcc.x << "\n";
    std::cout << "SIMD accumulator:   " << simdAcc.x << "\n";

    auto durationScalar = std::chrono::duration_cast<std::chrono::milliseconds>(endScalar - startScalar).count();
    auto durationSIMD = std::chrono::duration_cast<std::chrono::milliseconds>(endSIMD - startSIMD).count();

    std::cout << "Scalar Time: " << durationScalar << " ms\n";
    std::cout << "SIMD Time:   " << durationSIMD << " ms\n";

    if (durationSIMD < durationScalar) {
        float speedup = static_cast<float>(durationScalar) / static_cast<float>(durationSIMD);
        std::cout << ">> SUCCESS: SIMD is " << speedup << "x faster than Scalar!\n";
    } else {
        std::cout << ">> WARNING: SIMD executed slower or equal. Ensure you are compiling with optimization flags (-O2 "
                     "or -O3)!\n";
    }
}

int main() {
    RunUnitTests();
    RunSIMDBenchmark();
    return (g_PassedTests == g_TotalTests) ? 0 : 1;
}