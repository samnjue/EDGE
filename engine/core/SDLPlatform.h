#pragma once
#include "IPlatform.h"

using namespace std;

struct SDL_Window;

namespace edge {

class SDLPlatform : public IPlatform {
  public:
    SDLPlatform();
    ~SDLPlatform() override;

    bool Initialize() override;
    void Shutdown() override;

    bool CreateWindow(string_view title, int width, int height) override;
    void SwapBuffers() override;

    void* GetNativeWindowHandle() override { return m_Window; };

    void PumpEvents() override;
    bool PollEvent(Event& outEvent) override;

    double GetTime() override;

  private:
    SDL_Window* m_Window;
};

} // namespace edge