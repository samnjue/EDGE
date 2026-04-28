#include "SDLPlatform.h"
#include "Log.h"
#include <SDL3/SDL.h>
#include <string>

using namespace std;

namespace edge {
    SDLPlatform::SDLPlatform() : m_Window(nullptr) {}

    SDLPlatform::~SDLPlatform() {
        Shutdown();
    }

    bool SDLPlatform::Initialize() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            EDGE_LOG_ERROR(string("SDL could not initialize! SDL_Error: ") + SDL_GetError());
            return false;
        }
        EDGE_LOG_INFO("SDL Platform Initialized.");
        return true;
    }

    void SDLPlatform::Shutdown() {
        if (m_Window) {
            SDL_DestroyWindow(m_Window);
            m_Window = nullptr;
        }
        SDL_Quit();
        EDGE_LOG_INFO("SDLPlatform shutdown.");
    }

    bool SDLPlatform::CreateWindow(string_view title, int width, int height) {
        string safeTitle(title);

        m_Window = SDL_CreateWindow(safeTitle.c_str(), width, height, SDL_WINDOW_RESIZABLE);
        
        if (!m_Window) {
            EDGE_LOG_ERROR(string("Window could not be created. SDL_Error: ") + SDL_GetError());
            return false;
        }
        return true;
    }

    void SDLPlatform::SwapBuffers() {
        // Attach a renderer first
    }

    void SDLPlatform::PumpEvents() {
        SDL_PumpEvents();
    }

    bool SDLPlatform::PollEvent(Event &outEvent) {
        SDL_Event sdlEvent;
        if (SDL_PollEvent(&sdlEvent)) {
            switch (sdlEvent.type) {
            case SDL_EVENT_QUIT:
                outEvent.type = EventType::WindowClose;
                break;
                
            case SDL_EVENT_WINDOW_RESIZED:
                outEvent.type = EventType::WindowResize;
                outEvent.windowResize.width = sdlEvent.window.data1;
                outEvent.windowResize.height = sdlEvent.window.data2;
                break;

            case SDL_EVENT_KEY_DOWN:
                outEvent.type = EventType::KeyDown;
                outEvent.keyboard.key = static_cast<int>(sdlEvent.key.key);
                break;

            case SDL_EVENT_KEY_UP:
                outEvent.type = EventType::KeyUp;
                outEvent.keyboard.key = static_cast<int>(sdlEvent.key.key);
                break;

            case SDL_EVENT_MOUSE_MOTION:
                outEvent.type = EventType::MouseMove;
                outEvent.mouseMove.x = sdlEvent.motion.x;
                outEvent.mouseMove.y = sdlEvent.motion.y;
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                outEvent.type = EventType::MouseButtonDown;
                outEvent.mouseButton.button = sdlEvent.button.button;
                break;

            case SDL_EVENT_MOUSE_BUTTON_UP:
                outEvent.type = EventType::MouseButtonUp;
                outEvent.mouseButton.button = sdlEvent.button.button;
                break;

            default:
                outEvent.type = EventType::None;
                break;
            }
            return true;
        }
        return false;
    }

    double SDLPlatform::GetTime() {
        return static_cast<double>(SDL_GetTicks()) / 1000.0;
    }

    unique_ptr<IPlatform> IPlatform::Create() {
        return make_unique<SDLPlatform>();
    }
}