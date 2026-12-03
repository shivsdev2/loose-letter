#include "utils.hpp"

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

#include <filesystem>
#include <algorithm>
#include <cctype>

std::string getExeDir()
{
    char path[1024];

#ifdef _WIN32
    DWORD len = GetModuleFileNameA(NULL, path, sizeof(path));
    if (len == 0 || len >= sizeof(path)) return ".";
#elif defined(__APPLE__)
    uint32_t size = sizeof(path);
    if (_NSGetExecutablePath(path, &size) != 0) return ".";
#else
    ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len == -1) return ".";
    path[len] = '\0';
#endif

    return std::filesystem::path(path).parent_path().string();
}

std::vector<int> findText(const std::string& text, const std::string& search)
{
    std::vector<int> results;
    if (search.empty()) return results;

    std::string lowerText = text;
    std::string lowerSearch = search;
    for (char& c : lowerText) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (char& c : lowerSearch) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    size_t pos = 0;
    while ((pos = lowerText.find(lowerSearch, pos)) != std::string::npos)
    {
        results.push_back(static_cast<int>(pos));
        pos++;
    }
    return results;
}

int countWords(const Editor& editor, const std::vector<Word>& words)
{
    int count = 0;
    bool insideWord = false;

    for (char c : editor.text)
    {
        if (c == ' ' || c == '\n' || c == '\t')
            insideWord = false;
        else if (!insideWord)
        {
            insideWord = true;
            count++;
        }
    }

    return count + static_cast<int>(words.size());
}
