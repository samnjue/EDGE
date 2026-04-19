#pragma once
#include <source_location>
#include <string_view>

using namespace std;

namespace edge {
    enum class LogLevel {
        Debug,
        Info,
        Warn,
        Error,
    };

    class Log {
      public:
        static void Init();
        static void Shutdown();
        static void Print(LogLevel level, string_view message,
                          const source_location location = source_location::current());
    };
}

#define EDGE_LOG_DEBUG(msg) edge::Log::Print(edge::LogLevel::Debug, msg);
#define EDGE_LOG_INFO(msg) edge::Log::Print(edge::LogLevel::Info, msg);
#define EDGE_LOG_WARN(msg) edge::Log::Print(edge::LogLevel::Warn, msg);
#define EDGE_LOG_ERROR(msg) edge::Log::Print(edge::LogLevel::Error, msg);