#pragma once
#include "Event.h"
#include <memory>
#include <string_view>

using namespace std;

namespace edge {

class IPlatform {
  public:
    virtual ~IPlatform() = default;

    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;

    // Windowing
    virtual bool CreateWindow(string_view title, int width, int height) = 0;
    virtual void SwapBuffers() = 0;

    // Native window handle for RHI surface creation
    virtual void* GetNativeWindowHandle() = 0;

    // Events
    virtual void PumpEvents() = 0;
    virtual bool PollEvent(Event& outEvent) = 0;

    // Timing
    virtual double GetTime() = 0;

    static unique_ptr<IPlatform> Create();
};

} // namespace edge