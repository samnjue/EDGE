#include "Core.h"
#include "core/IPlatform.h"
#include "core/Log.h"
#include <memory>

using namespace std;
namespace edge {
    unique_ptr<IPlatform> platform;

    bool InitializeEDGE() {
        Log::Init();

        platform = IPlatform::Create(); 

        if (!platform->Initialize()) {
            EDGE_LOG_ERROR("Failed to initialize platform.");
            return false;
        }

        if (!platform->CreateWindow("EDGE Sandbox", 800, 600)) {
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
                }
                else if (event.type == EventType::KeyDown) {
                    EDGE_LOG_INFO(string("Key Pressed: ") + to_string(event.keyboard.key));
                }
                else if (event.type == EventType::MouseButtonDown) {
                    EDGE_LOG_INFO(string("Mouse Button Pressed: ") + to_string(event.mouseButton.button));
                }
                else if (event.type == EventType::WindowResize) {
                    EDGE_LOG_INFO(string("Window Resized: ") + 
                                  to_string(event.windowResize.width) + "x" + 
                                  to_string(event.windowResize.height));
                }
            }
        }
    }

    void ShutdownEDGE() {
        if (platform) {
            platform.reset();
        }

        EDGE_LOG_INFO("EDGE Shutdown Safely.");

        Log::Shutdown();
    }
}