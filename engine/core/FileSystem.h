#pragma once
#include <string>
#include <string_view>
#include <vector>

using namespace std;

namespace edge {
    class FileSystem {
      public:
        static bool Exists(string_view path);
        static string ReadTextFile(string_view path);
        static bool WriteTextFile(string_view path, string_view content);
        static vector<string> ListDirectory(string_view path);
    };
}