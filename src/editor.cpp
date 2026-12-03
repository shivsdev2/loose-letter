#include "editor.hpp"
#include "utils.hpp"
#include "physics.hpp"
#include "raylib.h"
#include <cmath>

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

void moveVertical(Editor& editor, bool down)
{
    int start = editor.lineStart(editor.cursor);
    int column = editor.cursor - start;

    if (down)
    {
        int end = editor.lineEnd(editor.cursor);
        if (end < static_cast<int>(editor.text.size()))
        {
            int nextStart = end + 1;
            int nextEnd = editor.lineEnd(nextStart);
            editor.cursor = std::min(nextStart + column, nextEnd);
        }
    }
    else
    {
        if (start > 0)
        {
            int previousEnd = start - 1;
            int previousStart = editor.lineStart(previousEnd);
            editor.cursor = std::min(previousStart + column, previousEnd);
        }
    }
}

void updateSearch(Search& search, Editor& editor, std::vector<Word>& words)
{
    search.matches.clear();
    search.wordMatches.clear();
    if (search.query.empty()) return;

    search.matches = findText(editor.text, search.query);

    for (int i = 0; i < static_cast<int>(words.size()); i++)
        if (!findText(words[i].text, search.query).empty())
            search.wordMatches.push_back(i);
}

void handleEditor(Editor& editor, Search& search, Font font,
                  b2WorldId world, std::vector<Word>& words, bool physicsEnabled)
{
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    if (ctrl)
    {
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

        if (IsKeyPressed(KEY_DELETE)) clearWords(world, words);

        editor.clampCursor();
        return;
    }

    int key = GetCharPressed();
    while (key > 0)
    {
        if (key >= 32 && key <= 126)
        {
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

    // Continuous delete with acceleration
    static float backspaceHoldTime = 0.0f;
    static float deleteHoldTime = 0.0f;
    static float backspaceAccumulator = 0.0f;
    static float deleteAccumulator = 0.0f;
    float dt = GetFrameTime();

    bool backspaceDown = IsKeyDown(KEY_BACKSPACE);
    bool deleteDown = IsKeyDown(KEY_DELETE);

    if (backspaceDown && editor.cursor > 0)
    {
        backspaceHoldTime += dt;
        float initialDelay = 0.4f;
        float repeatRate = ctrl ? 0.02f : 0.05f; // Faster with Ctrl
        float minRate = ctrl ? 0.005f : 0.015f;

        if (backspaceHoldTime >= initialDelay)
        {
            float acceleratedRate = std::max(minRate, repeatRate * std::powf(0.85f, (backspaceHoldTime - initialDelay) * 10.0f));
            backspaceAccumulator += dt;
            while (backspaceAccumulator >= acceleratedRate && editor.cursor > 0)
            {
                editor.text.erase(editor.cursor - 1, 1);
                editor.cursor--;
                backspaceAccumulator -= acceleratedRate;
            }
        }
    }
    else
    {
        backspaceHoldTime = 0.0f;
        backspaceAccumulator = 0.0f;
    }

    if (deleteDown && editor.cursor < static_cast<int>(editor.text.size()))
    {
        deleteHoldTime += dt;
        float initialDelay = 0.4f;
        float repeatRate = ctrl ? 0.02f : 0.05f; // Faster with Ctrl
        float minRate = ctrl ? 0.005f : 0.015f;

        if (deleteHoldTime >= initialDelay)
        {
            float acceleratedRate = std::max(minRate, repeatRate * std::powf(0.85f, (deleteHoldTime - initialDelay) * 10.0f));
            deleteAccumulator += dt;
            while (deleteAccumulator >= acceleratedRate && editor.cursor < static_cast<int>(editor.text.size()))
            {
                editor.text.erase(editor.cursor, 1);
                deleteAccumulator -= acceleratedRate;
            }
        }
    }
    else
    {
        deleteHoldTime = 0.0f;
        deleteAccumulator = 0.0f;
    }

    if (IsKeyPressed(KEY_LEFT) && editor.cursor > 0) editor.cursor--;
    if (IsKeyPressed(KEY_RIGHT) && editor.cursor < static_cast<int>(editor.text.size())) editor.cursor++;
    if (IsKeyPressed(KEY_UP)) moveVertical(editor, false);
    if (IsKeyPressed(KEY_DOWN)) moveVertical(editor, true);

    if (IsKeyPressed(KEY_SPACE))
    {
        if (physicsEnabled)
        {
            int end = editor.cursor - 1;
            while (end >= 0 && (editor.text[end] == ' ' || editor.text[end] == '\t'))
                end--;

            if (end >= 0 && editor.text[end] != '\n')
            {
                int start = end;
                while (start >= 0 && editor.text[start] != ' ' &&
                       editor.text[start] != '\n' && editor.text[start] != '\t')
                    start--;
                start++;

                std::string word = editor.text.substr(start, end - start + 1);
                int lineStart = editor.lineStart(start);
                std::string before = editor.text.substr(lineStart, start - lineStart);

                float x = PAD + MeasureTextEx(font, before.c_str(), editor.fontSize, 1.0f).x;
                float y = PAD + 40.0f - editor.scroll + editor.lineOf(start) * editor.lineHeight();

                dropWord(word, x, y, font, editor, world, words);

                editor.text.erase(start, end - start + 1);
                editor.cursor = start;
            }
        }

        editor.text.insert(editor.cursor, " ");
        editor.cursor++;
    }

    if (IsKeyPressed(KEY_F2)) editor.fontSize = std::max(10.0f, editor.fontSize - 2);
    if (IsKeyPressed(KEY_F3)) editor.fontSize = std::min(60.0f, editor.fontSize + 2);

    editor.clampCursor();
}void handleSearch(Search& search, Editor& editor, std::vector<Word>& words)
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
        float y = PAD + 40.0f - editor.scroll + line * editor.lineHeight();

        if (y < PAD + 40.0f) editor.scroll -= PAD + 40.0f - y;
        if (y > GetScreenHeight() - 120.0f) editor.scroll += y - (GetScreenHeight() - 120.0f);
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        search.open = false;
        search.query.clear();
        search.matches.clear();
        search.wordMatches.clear();
        search.cursor = 0;
        search.cycle = -1;
    }
}