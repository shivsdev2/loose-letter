#include "editor.hpp"
#include "utils.hpp"
#include "physics.hpp"
#include "raylib.h"
#include <algorithm>

void Editor::clampCursor()
{
    cursor = std::max(0, std::min(cursor, static_cast<int>(text.size())));
}

int Editor::lineStart(int pos) const
{
    if (pos <= 0) return 0;
    int p = static_cast<int>(text.rfind('\n', pos - 1));
    return p < 0 ? 0 : p + 1;
}

int Editor::lineEnd(int pos) const
{
    int p = static_cast<int>(text.find('\n', pos));
    return p < 0 ? static_cast<int>(text.size()) : p;
}

int Editor::lineOf(int pos) const
{
    int line = 0;
    for (int i = 0; i < pos && i < static_cast<int>(text.size()); i++)
        if (text[i] == '\n') line++;
    return line;
}

const std::vector<std::string>& Editor::lines() const
{
    if (!lineCacheValid || lineCacheText != text)
    {
        lineCache = splitLines(text);
        lineCacheText = text;
        lineCacheValid = true;
    }
    return lineCache;
}

void updateSearch(Search& search, Editor& editor, std::vector<Word>& words)
{
    search.matches.clear();
    search.wordMatches.clear();
    search.lineMatches.clear();
    if (search.query.empty()) return;

    search.matches = findText(editor.text, search.query);

    const std::vector<std::string>& lines = editor.lines();
    search.lineMatches.reserve(lines.size());
    for (const auto& line : lines)
        search.lineMatches.push_back(findText(line, search.query));

    for (int i = 0; i < static_cast<int>(words.size()); i++)
        if (containsText(words[i].text, search.query))
            search.wordMatches.push_back(i);
}

namespace
{
void dropWordAtCursor(Editor& editor, const Font& font, b2WorldId world, std::vector<Word>& words)
{
    int end = editor.cursor - 1;
    while (end >= 0 && (editor.text[end] == ' ' || editor.text[end] == '\t'))
        end--;

    if (end < 0 || editor.text[end] == '\n') return;

    int start = end;
    while (start >= 0 && editor.text[start] != ' ' &&
           editor.text[start] != '\n' && editor.text[start] != '\t')
        start--;
    start++;

    const std::string word = editor.text.substr(start, end - start + 1);
    const int lineStart = editor.lineStart(start);
    const std::string before = editor.text.substr(lineStart, start - lineStart);
    const float x = Constants::TEXT_LEFT + MeasureTextEx(font, before.c_str(), editor.fontSize, 1.0f).x;
    const float y = Constants::PAD + Constants::TOP_PADDING - editor.scroll + editor.lineOf(start) * editor.lineHeight();

    dropWord(word, x, y, font, editor, world, words);
    editor.text.erase(start, end - start + 1);
    editor.cursor = start;
}
}

void handleEditor(Editor& editor, Search& search, const Font& font,
                  b2WorldId world, std::vector<Word>& words, bool physicsEnabled)
{
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if (ctrl)
    {
        editor.backspaceRepeatTimer = 0.0f;
        editor.deleteRepeatTimer = 0.0f;
        if (IsKeyPressed(KEY_C)) SetClipboardText(editor.text.c_str());

        if (IsKeyPressed(KEY_V))
        {
            const char* clipboard = GetClipboardText();
            if (clipboard)
            {
                std::string pasted;
                for (const char* p = clipboard; *p; p++)
                    if (*p != '\r') pasted += *p;
                editor.text.insert(editor.cursor, pasted);
                editor.cursor += static_cast<int>(pasted.size());
            }
        }

        if (IsKeyPressed(KEY_DELETE)) clearWords(words);

        editor.clampCursor();
        return;
    }

    int key = GetCharPressed();
    while (key > 0)
    {
        if (key >= 32 && key <= 126)
        {
            if (key == ' ' && physicsEnabled)
                dropWordAtCursor(editor, font, world, words);
            editor.text.insert(editor.cursor, 1, static_cast<char>(key));
            editor.cursor++;
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_ENTER))
    {
        editor.text.insert(editor.cursor, "\n");
        editor.cursor++;
    }

    const float dt = GetFrameTime();
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        if (editor.cursor > 0)
        {
            editor.text.erase(editor.cursor - 1, 1);
            editor.cursor--;
        }
        editor.backspaceRepeatTimer = Constants::BACKSPACE_INITIAL_DELAY;
    }
    else if (IsKeyDown(KEY_BACKSPACE))
    {
        editor.backspaceRepeatTimer -= dt;
        if (editor.backspaceRepeatTimer <= 0.0f)
        {
            if (editor.cursor > 0)
            {
                editor.text.erase(editor.cursor - 1, 1);
                editor.cursor--;
            }
            editor.backspaceRepeatTimer = Constants::BACKSPACE_REPEAT_DELAY;
        }
    }
    else editor.backspaceRepeatTimer = 0.0f;

    if (IsKeyPressed(KEY_DELETE))
    {
        if (editor.cursor < static_cast<int>(editor.text.size()))
            editor.text.erase(editor.cursor, 1);
        editor.deleteRepeatTimer = Constants::DELETE_INITIAL_DELAY;
    }
    else if (IsKeyDown(KEY_DELETE))
    {
        editor.deleteRepeatTimer -= dt;
        if (editor.deleteRepeatTimer <= 0.0f)
        {
            if (editor.cursor < static_cast<int>(editor.text.size()))
                editor.text.erase(editor.cursor, 1);
            editor.deleteRepeatTimer = Constants::DELETE_REPEAT_DELAY;
        }
    }
    else editor.deleteRepeatTimer = 0.0f;

    if (IsKeyPressed(KEY_LEFT) && editor.cursor > 0) editor.cursor--;
    if (IsKeyPressed(KEY_RIGHT) && editor.cursor < static_cast<int>(editor.text.size())) editor.cursor++;
    if (IsKeyPressed(KEY_UP))
    {
        int start = editor.lineStart(editor.cursor);
        int column = editor.cursor - start;
        if (start > 0)
        {
            int previousEnd = start - 1;
            int previousStart = editor.lineStart(previousEnd);
            editor.cursor = std::min(previousStart + column, previousEnd);
        }
    }
    if (IsKeyPressed(KEY_DOWN))
    {
        int start = editor.lineStart(editor.cursor);
        int column = editor.cursor - start;
        int end = editor.lineEnd(editor.cursor);
        if (end < static_cast<int>(editor.text.size()))
        {
            int nextStart = end + 1;
            int nextEnd = editor.lineEnd(nextStart);
            editor.cursor = std::min(nextStart + column, nextEnd);
        }
    }

    if (IsKeyPressed(KEY_F2)) editor.fontSize = std::max(Constants::FONT_SIZE_MIN, editor.fontSize - Constants::FONT_SIZE_STEP);
    if (IsKeyPressed(KEY_F3)) editor.fontSize = std::min(Constants::FONT_SIZE_MAX, editor.fontSize + Constants::FONT_SIZE_STEP);

    editor.clampCursor();
}

void handleSearch(Search& search, Editor& editor, std::vector<Word>& words)
{
    int key = GetCharPressed();
    while (key > 0)
    {
        if (key >= 32 && key <= 126)
        {
            search.query.insert(search.cursor, 1, static_cast<char>(key));
            search.cursor++;
            updateSearch(search, editor, words);
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && search.cursor > 0)
    {
        search.query.erase(search.cursor - 1, 1);
        search.cursor--;
        updateSearch(search, editor, words);
    }

    if (IsKeyPressed(KEY_DELETE) && search.cursor < static_cast<int>(search.query.size()))
    {
        search.query.erase(search.cursor, 1);
        updateSearch(search, editor, words);
    }

    if (IsKeyPressed(KEY_LEFT) && search.cursor > 0) search.cursor--;
    if (IsKeyPressed(KEY_RIGHT) && search.cursor < static_cast<int>(search.query.size())) search.cursor++;

    if (IsKeyPressed(KEY_ENTER) && !search.matches.empty())
    {
        search.cycle++;
        if (search.cycle >= static_cast<int>(search.matches.size())) search.cycle = 0;

        editor.cursor = search.matches[search.cycle];
        editor.clampCursor();

        int line = editor.lineOf(editor.cursor);
        float y = Constants::PAD + Constants::TOP_PADDING - editor.scroll + line * editor.lineHeight();

        if (y < Constants::PAD + Constants::TOP_PADDING) editor.scroll -= Constants::PAD + Constants::TOP_PADDING - y;
        if (y > GetScreenHeight() - 120.0f) editor.scroll += y - (GetScreenHeight() - 120.0f);
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        search.open = false;
        search.query.clear();
        search.matches.clear();
        search.wordMatches.clear();
        search.lineMatches.clear();
        search.cursor = 0;
        search.cycle = -1;
    }
}

std::vector<std::string> splitLines(const std::string& text)
{
    std::vector<std::string> lines;
    std::string current;

    for (char c : text)
    {
        if (c == '\n')
        {
            lines.push_back(current);
            current.clear();
        }
        else current += c;
    }
    lines.push_back(current);

    return lines;
}