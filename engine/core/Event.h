#pragma once

namespace edge {
    enum class EventType {
        None = 0,
        WindowClose,
        WindowResize,
        KeyDown,
        KeyUp,
        MouseMove,
        MouseButtonDown,
        MouseButtonUp
    };

    struct Event {
        EventType type;

        // Using int for keys and buttons right now to keep things simple. 
        // Map these to a custom edge::KeyCode enum for stricter abstraction later.
        union {
            struct {
                int width, height;
            } windowResize;

            struct {
                int key;
            } keyboard;

            struct {
                float x, y;
            } mouseMove;

            struct {
                int button;
            } mouseButton;
        };
    };
}