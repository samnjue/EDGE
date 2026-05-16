#include "Log.h"
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

namespace edge {

namespace {
ofstream s_LogFile;
}

void Log::Init() {
    s_LogFile.open("edge.log", ios::out | ios::trunc);
    if (!s_LogFile.is_open()) { cerr << "[ ERROR ] Failed to open edge.log for writing!" << endl; }

    EDGE_LOG_INFO("Logging System Initialized.");
}

void Log::Shutdown() {
    EDGE_LOG_INFO("Logging System Shutdown.");
    if (s_LogFile.is_open()) { s_LogFile.close(); }
}

void Log::Print(LogLevel level, string_view message, const source_location location) {
    string_view levelStr;
    switch (level) {
    case LogLevel::Debug:
        levelStr = "[ DEBUG ]";
        break;
    case LogLevel::Info:
        levelStr = "[ INFO ]";
        break;
    case LogLevel::Warn:
        levelStr = "[ WARN ]";
        break;
    case LogLevel::Error:
        levelStr = "[ ERROR ]";
        break;
    }

    auto now = chrono::system_clock::now();
    auto in_time_t = chrono::system_clock::to_time_t(now);
    stringstream timeStream;
#ifdef _WIN32
    struct tm timeinfo;
    localtime_s(&timeinfo, &in_time_t);
    timeStream << std::put_time(&timeinfo, "%H:%M:%S");
#else
    timeStream << std::put_time(std::localtime(&in_time_t), "%H:%M:%S");
#endif
    string timeStr = timeStream.str();

    string_view filePath = location.file_name();
    size_t lastSlash = filePath.find_last_of("/\\");
    if (lastSlash != string_view::npos) { filePath = filePath.substr(lastSlash + 1); }

    string finalMessage = "[" + string(filePath) + ":" + to_string(location.line()) + "]\n" + "[" + timeStr + "] " +
                          string(levelStr) + " " + string(message);

    if (level == LogLevel::Error) {
        cerr << finalMessage << endl;
    } else {
        cout << finalMessage << endl;
    }

    if (s_LogFile.is_open()) { s_LogFile << finalMessage << endl; }
}

} // namespace edge