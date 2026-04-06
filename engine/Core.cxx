#include "Core.h"
#include <SDL3/SDL.h>
#include <iostream>

using namespace std;

namespace edge {
    SDL_Window* window = nullptr;

    bool InitializeEDGE() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << "\n";
            return false;
        }

        window = SDL_CreateWindow(
            "EDGE Sandbox", 
            800, 
            600, 
            0
        );

        if (!window) {
            cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << "\n";
            return false;
        }

        cout << "EDGE Initialized Successfully!\n";
        return true;
    }

    void Run() {
        bool isRunning = true;
        SDL_Event event;

        while (isRunning) {
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    isRunning = false;
                }
            }
        }
    }

    void ShutdownEDGE() {
        if (window) {
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
        cout << "EDGE Shutdown Safely.\n";
    }
}