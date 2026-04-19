#include "FileSystem.h"
#include "Log.h"
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace std;

namespace fs = filesystem;

namespace edge {
    bool FileSystem::Exists(string_view path) {
        return fs::exists(path);
    }

    string FileSystem::ReadTextFile(string_view path) {
        if (!Exists(path)) {
            EDGE_LOG_ERROR(string("Cannot read file, does not exist: ") + string(path));
            return "";
        }

        ifstream file(path.data(), ios::in | ios::binary);
        if (!file) {
            EDGE_LOG_ERROR(string("Failed to open file for reading: ") + string(path));
            return "";
        }

        stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    bool FileSystem::WriteTextFile(string_view path, string_view content) {
        ofstream file(path.data(), ios::out | ios::trunc);
        if (!file) {
            EDGE_LOG_ERROR(string("Failed to open file for writing: ") + string(path));
            return false;
        }

        file << content;
        return true;
    }

    vector<string> FileSystem::ListDirectory(string_view path) {
        vector<string> result;

        if (!Exists(path) || !fs::is_directory(path)) {
            EDGE_LOG_WARN(string("Directory does not exist or is invalid: ") + string(path));
            return result;
        }

        for (const auto &entry : fs::directory_iterator(path)) {
            result.push_back(entry.path().string());
        }

        return result;
    }
}