#include "utils.hpp"

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

#include <filesystem>
#include <cctype>

namespace
{
std::string toLower(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (unsigned char c : text)
        result += static_cast<char>(std::tolower(c));
    return result;
}
}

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

    const std::string lowerText = toLower(text);
    const std::string lowerSearch = toLower(search);

    size_t pos = 0;
    while ((pos = lowerText.find(lowerSearch, pos)) != std::string::npos)
    {
        results.push_back(static_cast<int>(pos));
        pos++;
    }
    return results;
}

bool containsText(const std::string& text, const std::string& search)
{
    if (search.empty()) return false;
    return toLower(text).find(toLower(search)) != std::string::npos;
}

int countWords(const Editor& editor, const std::vector<Word>& words)
{
    if (editor.countCacheValid &&
        editor.countCacheWordCount == words.size() &&
        editor.countCacheText == editor.text)
        return editor.countCacheResult;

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

    const int result = count + static_cast<int>(words.size());
    editor.countCacheText = editor.text;
    editor.countCacheWordCount = words.size();
    editor.countCacheResult = result;
    editor.countCacheValid = true;
    return result;
}
