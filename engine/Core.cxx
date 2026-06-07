#include "Core.h"
#include "core/IPlatform.h"
#include "core/Log.h"
#include "memory/MemoryManager.h"
#include "job/JobSystem.h"
#include <memory>
#include <string>

// Cascading error fixes
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef CreateWindow

using namespace std;

namespace edge {

unique_ptr<IPlatform> platform;

bool InitializeEDGE() {
    Log::Init();

    // Query System RAM
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    DWORDLONG availableRam = memInfo.ullAvailPhys;

    // Calculate dynamic budget: 25% of available free RAM
    size_t targetBudget = static_cast<size_t>(availableRam * 0.25);

    // 3. Clamp the budget (Min 256 MB, Max 2 GB)
    size_t minBudget = 256ULL * 1024 * 1024;  // 256 MB
    size_t maxBudget = 2048ULL * 1024 * 1024; // 2 GB

    size_t finalBudget = targetBudget;
    if (finalBudget < minBudget) finalBudget = minBudget;
    if (finalBudget > maxBudget) finalBudget = maxBudget;

    EDGE_LOG_INFO("Hardware Query: " + to_string(availableRam / (1024 * 1024)) + " MB available free RAM.");

    // Initialize the Memory Manager with the dynamic budget
    if (!edge::MemoryManager::Initialize(finalBudget)) {
        EDGE_LOG_ERROR("Failed to allocate master memory arena.");
        return false;
    }

    if (!edge::job::JobSystem::Initialize()) {
        EDGE_LOG_ERROR("Failed to initialize Job System.");
        return false;
    }

    platform = IPlatform::Create();

    if (!platform->Initialize()) {
        EDGE_LOG_ERROR("Failed to initialize platform.");
        return false;
    }

    if (!platform->CreateWindow("Prototype", 1000, 660)) {
        EDGE_LOG_ERROR("Failed to create window.");
        return false;
    }

    EDGE_LOG_INFO("EDGE Initialized Successfully!");
    return true;
}

void Run() {
    bool isRunning = true;
    Event event;

    while (isRunning) {
        while (platform->PollEvent(event)) {
            if (event.type == EventType::WindowClose) {
                EDGE_LOG_INFO("Window close event received.");
                isRunning = false;
            } else if (event.type == EventType::KeyDown) {
                EDGE_LOG_INFO(string("Key Pressed: ") + to_string(event.keyboard.key));
            } else if (event.type == EventType::MouseButtonDown) {
                EDGE_LOG_INFO(string("Mouse Button Pressed: ") + to_string(event.mouseButton.button));
            } else if (event.type == EventType::WindowResize) {
                EDGE_LOG_INFO(string("Window Resized: ") + to_string(event.windowResize.width) + "x" +
                              to_string(event.windowResize.height));
            }
        }
    }
}

void ShutdownEDGE() {
    if (platform) { platform.reset(); }

    EDGE_LOG_INFO("EDGE Shutdown Safely.");

    edge::job::JobSystem::Shutdown();

    edge::MemoryManager::Shutdown();

    Log::Shutdown();
}

} // namespace edge