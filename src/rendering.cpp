#include "rendering.hpp"
#include "utils.hpp"
#include "raylib.h"

void drawSearch(Search& search, Font font, int width)
{
    float x = 30, y = 60, w = width - 60, h = 34;

    DrawRectangleRounded({ x, y, w, h }, 0.3f, 8, Color{35, 37, 44, 255});

    const char* text = search.query.empty() ? "search..." : search.query.c_str();
    Color color = search.query.empty() ? Color{100, 105, 115, 255}
                                       : Color{220, 222, 230, 255};
    DrawTextEx(font, text, {x + 10, y + 8}, 18, 1, color);

    if ((int)(GetTime() * 2) % 2 == 0)
    {
        std::string before = search.query.substr(0, search.cursor);
        float cursorX = x + 10 + MeasureTextEx(font, before.c_str(), 18, 1).x;
        DrawLineEx({cursorX, y + 8}, {cursorX, y + 26}, 2, RAYWHITE);
    }

    int matches = static_cast<int>(search.matches.size());
    const char* count = TextFormat("%d match%s", matches, matches == 1 ? "" : "es");
    Vector2 size = MeasureTextEx(font, count, 14, 1);
    DrawTextEx(font, count, {x + w - size.x - 10, y + 9}, 14, 1, Color{150, 200, 150, 255});
}

void drawEditor(Editor& editor, Search& search, Font font, int screenHeight)
{
    std::vector<std::string> lines;
    std::string current;

    for (char c : editor.text)
    {
        if (c == '\n')
        {
            lines.push_back(current);
            current.clear();
        }
        else current += c;
    }
    lines.push_back(current);

    float top = PAD + 40.0f - editor.scroll;
    if (search.open) top += 40.0f;
    float bottomLimit = screenHeight - 38.0f;
    const int cursorLine = editor.lineOf(editor.cursor);

    DrawLine(TEXT_LEFT - 12, top, TEXT_LEFT - 12, bottomLimit,
             Color{45, 47, 54, 255});

    for (int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        float y = top + i * editor.lineHeight();
        if (y + editor.fontSize < 0 || y > screenHeight) continue;
        if (y + editor.fontSize > bottomLimit + 1.0f) continue;

        const char* lineNumber = TextFormat("%d", i + 1);
        const Vector2 lineNumberSize = MeasureTextEx(font, lineNumber, 16, 1);
        const bool currentLine = i == cursorLine;
        if (currentLine)
            DrawRectangle(PAD, y, GetScreenWidth() - PAD * 2, editor.fontSize,
                          Color{27, 30, 36, 255});
        DrawTextEx(font, lineNumber,
                   {TEXT_LEFT - 22 - lineNumberSize.x,
                    y + (editor.fontSize - lineNumberSize.y) / 2},
                   16, 1, currentLine ? Color{150, 180, 220, 255}
                                      : Color{90, 94, 104, 255});

        if (!search.query.empty())
        {
            std::vector<int> matches = findText(lines[i], search.query);
            for (int pos : matches)
            {
                std::string before = lines[i].substr(0, pos);
                std::string matched = lines[i].substr(pos, search.query.size());

                float x = TEXT_LEFT + MeasureTextEx(font, before.c_str(), editor.fontSize, 1).x;
                float width = MeasureTextEx(font, matched.c_str(), editor.fontSize, 1).x;

                DrawRectangle(x, y, width, editor.fontSize, Color{90, 80, 30, 200});
            }
        }

        if (!lines[i].empty())
            DrawTextEx(font, lines[i].c_str(), {TEXT_LEFT, y}, editor.fontSize, 1,
                       Color{220, 222, 230, 255});
    }

    const bool cursorVisible = search.open || (static_cast<int>(GetTime() * 2) % 2 == 0);
    if (cursorVisible)
    {
        int start = editor.lineStart(editor.cursor);
        const std::string before = editor.text.substr(start, editor.cursor - start);
        const float x = TEXT_LEFT + MeasureTextEx(font, before.c_str(), editor.fontSize, 1).x;
        float y = top + editor.lineOf(editor.cursor) * editor.lineHeight();
        if (y + editor.fontSize <= bottomLimit + 1.0f && y >= -editor.fontSize)
            DrawLineEx({x, y}, {x, y + editor.fontSize}, 2, Color{175, 205, 245, 255});
    }
}

void drawWords(std::vector<Word>& words, Search& search, Editor& editor, Font font)
{
    for (int i = 0; i < static_cast<int>(words.size()); i++)
    {
        if (!b2Body_IsValid(words[i].body)) continue;

        b2Vec2 pos = b2Body_GetPosition(words[i].body);
        b2Rot rotation = b2Body_GetRotation(words[i].body);
        float angle = atan2(rotation.s, rotation.c) * RAD2DEG;

        float width = MeasureTextEx(font, words[i].text.c_str(), editor.fontSize, 1).x;

        bool matched = false;
        for (int index : search.wordMatches)
            if (index == i) { matched = true; break; }

        if (matched)
            DrawRectanglePro({pos.x * SCALE, pos.y * SCALE, width, editor.fontSize},
                             {width / 2, editor.fontSize / 2}, angle,
                             Color{120, 80, 20, 160});

        DrawTextPro(font, words[i].text.c_str(), {pos.x * SCALE, pos.y * SCALE},
                    {width / 2, editor.fontSize / 2}, angle, editor.fontSize, 1,
                    matched ? Color{255, 230, 150, 255} : Color{235, 190, 110, 255});
    }
}
