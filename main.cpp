#include "raylib.h"
#include "box2d/box2d.h"

#include <string>
#include <vector>
#include <filesystem>
#include <cmath>
#include <algorithm>
#include <cctype>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

using namespace std;

#define SCALE 30.0f
#define PAD 30.0f

string getExeDir()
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

    return filesystem::path(path).parent_path().string();
}

struct Word
{
    string text;
    b2BodyId body;
};

struct Editor
{
    string text;
    int cursor = 0;
    float scroll = 0;
    float fontSize = 22;

    float lineHeight() { return fontSize * 1.45f; }

    int lineStart(int pos)
    {
        if (pos <= 0) return 0;
        int p = (int)text.rfind('\n', pos - 1);
        return p < 0 ? 0 : p + 1;
    }

    int lineEnd(int pos)
    {
        int p = (int)text.find('\n', pos);
        return p < 0 ? (int)text.size() : p;
    }

    int lineOf(int pos)
    {
        int line = 0;
        for (int i = 0; i < pos && i < (int)text.size(); i++)
            if (text[i] == '\n') line++;
        return line;
    }

    void clampCursor()
    {
        cursor = max(0, min(cursor, (int)text.size()));
    }
};

struct Search
{
    bool open = false;
    string query;
    int cursor = 0;
    int cycle = -1;
    vector<int> matches;
    vector<int> wordMatches;
};

vector<int> findText(string text, string search)
{
    vector<int> results;
    if (search.empty()) return results;

    for (char& c : text) c = (char)tolower((unsigned char)c);
    for (char& c : search) c = (char)tolower((unsigned char)c);

    size_t pos = 0;
    while ((pos = text.find(search, pos)) != string::npos)
    {
        results.push_back((int)pos);
        pos++;
    }
    return results;
}

void updateSearch(Search& search, Editor& editor, vector<Word>& words)
{
    search.matches.clear();
    search.wordMatches.clear();
    if (search.query.empty()) return;

    search.matches = findText(editor.text, search.query);

    for (int i = 0; i < (int)words.size(); i++)
        if (!findText(words[i].text, search.query).empty())
            search.wordMatches.push_back(i);
}

void createWalls(b2WorldId world, b2BodyId& ground, b2BodyId& leftWall,
                 b2BodyId& rightWall, int width, int height)
{
    if (b2Body_IsValid(ground)) b2DestroyBody(ground);
    if (b2Body_IsValid(leftWall)) b2DestroyBody(leftWall);
    if (b2Body_IsValid(rightWall)) b2DestroyBody(rightWall);

    b2BodyDef bodyDef = b2DefaultBodyDef();
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.material.friction = 0.5f;
    shapeDef.material.restitution = 0.1f;

    bodyDef.position = { width / 2.0f / SCALE, (height - 30) / SCALE };
    ground = b2CreateBody(world, &bodyDef);
    b2Polygon groundBox = b2MakeBox(width / 2.0f / SCALE, 0.5f / SCALE);
    b2CreatePolygonShape(ground, &shapeDef, &groundBox);

    b2ShapeDef wallDef = b2DefaultShapeDef();
    wallDef.material.friction = 0.3f;
    wallDef.material.restitution = 0.2f;

    bodyDef.position = { 0.5f / SCALE, height / 2.0f / SCALE };
    leftWall = b2CreateBody(world, &bodyDef);
    b2Polygon leftBox = b2MakeBox(0.5f / SCALE, height / 2.0f / SCALE);
    b2CreatePolygonShape(leftWall, &wallDef, &leftBox);

    bodyDef.position = { (width - 1) / SCALE, height / 2.0f / SCALE };
    rightWall = b2CreateBody(world, &bodyDef);
    b2Polygon rightBox = b2MakeBox(0.5f / SCALE, height / 2.0f / SCALE);
    b2CreatePolygonShape(rightWall, &wallDef, &rightBox);
}

void dropWord(string text, float x, float y, Font font, Editor& editor,
              b2WorldId world, vector<Word>& words)
{
    if (text.empty()) return;

    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = { x / SCALE, y / SCALE };
    b2BodyId body = b2CreateBody(world, &bodyDef);

    float width = MeasureTextEx(font, text.c_str(), editor.fontSize, 1.0f).x;
    float halfWidth = width / SCALE / 2.0f;
    if (halfWidth < 0.2f) halfWidth = 0.2f;

    b2Polygon box = b2MakeBox(halfWidth, 0.45f);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 1.0f;
    shapeDef.material.friction = 0.5f;
    shapeDef.material.restitution = 0.1f;
    b2CreatePolygonShape(body, &shapeDef, &box);

    words.push_back({ text, body });
}

void clearWords(b2WorldId world, vector<Word>& words)
{
    for (auto& word : words)
        if (b2Body_IsValid(word.body)) b2DestroyBody(word.body);
    words.clear();
}

void applyPhysicsToAllText(Editor& editor, b2WorldId world, vector<Word>& words, Font font)
{
    vector<string> lines;
    string current;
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

    for (int i = 0; i < (int)lines.size(); i++)
    {
        string line = lines[i];
        int pos = 0;
        while (pos < (int)line.size())
        {
            while (pos < (int)line.size() && (line[pos] == ' ' || line[pos] == '\t')) pos++;
            if (pos >= (int)line.size()) break;
            int start = pos;
            while (pos < (int)line.size() && line[pos] != ' ' && line[pos] != '\t') pos++;
            string word = line.substr(start, pos - start);
            if (!word.empty())
            {
                string before = line.substr(0, start);
                float x = PAD + MeasureTextEx(font, before.c_str(), editor.fontSize, 1.0f).x;
                float y = PAD + 40.0f + i * editor.lineHeight();
                dropWord(word, x, y, font, editor, world, words);
            }
        }
    }
    editor.text.clear();
    editor.cursor = 0;
    editor.scroll = 0.0f;
}

void convertPhysicsToText(Editor& editor, b2WorldId world, vector<Word>& words, Font font)
{
    if (words.empty()) return;

    vector<pair<float, string>> wordPositions;
    for (auto& word : words)
    {
        if (!b2Body_IsValid(word.body)) continue;
        b2Vec2 pos = b2Body_GetPosition(word.body);
        wordPositions.push_back({pos.y * SCALE, word.text});
    }

    sort(wordPositions.begin(), wordPositions.end(), 
         [](const auto& a, const auto& b) { return a.first < b.first; });

    string result;
    float lastY = -1000.0f;
    for (auto& wp : wordPositions)
    {
        if (lastY >= 0 && wp.first - lastY > editor.fontSize * 1.0f)
        {
            result += "\n";
        }
        if (!result.empty() && result.back() != '\n')
        {
            result += " ";
        }
        result += wp.second;
        lastY = wp.first;
    }

    clearWords(world, words);
    editor.text = result;
    editor.cursor = (int)editor.text.size();
}

int countWords(Editor& editor, vector<Word>& words)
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

    return count + (int)words.size();
}

void moveVertical(Editor& editor, bool down)
{
    int start = editor.lineStart(editor.cursor);
    int column = editor.cursor - start;

    if (down)
    {
        int end = editor.lineEnd(editor.cursor);
        if (end < (int)editor.text.size())
        {
            int nextStart = end + 1;
            int nextEnd = editor.lineEnd(nextStart);
            editor.cursor = min(nextStart + column, nextEnd);
        }
    }
    else
    {
        if (start > 0)
        {
            int previousEnd = start - 1;
            int previousStart = editor.lineStart(previousEnd);
            editor.cursor = min(previousStart + column, previousEnd);
        }
    }
}

void handleEditor(Editor& editor, Search& search, Font font,
                  b2WorldId world, vector<Word>& words, bool physicsEnabled)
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
                string pasted;
                for (const char* p = clipboard; *p; p++)
                    if (*p != '\r') pasted += *p;
                editor.text.insert(editor.cursor, pasted);
                editor.cursor += (int)pasted.size();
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
            editor.text.insert(editor.cursor, 1, (char)key);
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
            float acceleratedRate = max(minRate, repeatRate * powf(0.85f, (backspaceHoldTime - initialDelay) * 10.0f));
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

    if (deleteDown && editor.cursor < (int)editor.text.size())
    {
        deleteHoldTime += dt;
        float initialDelay = 0.4f;
        float repeatRate = ctrl ? 0.02f : 0.05f; // Faster with Ctrl
        float minRate = ctrl ? 0.005f : 0.015f;

        if (deleteHoldTime >= initialDelay)
        {
            float acceleratedRate = max(minRate, repeatRate * powf(0.85f, (deleteHoldTime - initialDelay) * 10.0f));
            deleteAccumulator += dt;
            while (deleteAccumulator >= acceleratedRate && editor.cursor < (int)editor.text.size())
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
    if (IsKeyPressed(KEY_RIGHT) && editor.cursor < (int)editor.text.size()) editor.cursor++;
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

                string word = editor.text.substr(start, end - start + 1);
                int lineStart = editor.lineStart(start);
                string before = editor.text.substr(lineStart, start - lineStart);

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

    if (IsKeyPressed(KEY_F2)) editor.fontSize = max(10.0f, editor.fontSize - 2);
    if (IsKeyPressed(KEY_F3)) editor.fontSize = min(60.0f, editor.fontSize + 2);

    editor.clampCursor();
}

void handleSearch(Search& search, Editor& editor, vector<Word>& words)
{
    int key = GetCharPressed();
    while (key > 0)
    {
        if (key >= 32 && key <= 126)
        {
            search.query.insert(search.cursor, 1, (char)key);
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

    if (IsKeyPressed(KEY_DELETE) && search.cursor < (int)search.query.size())
    {
        search.query.erase(search.cursor, 1);
        updateSearch(search, editor, words);
    }

    if (IsKeyPressed(KEY_LEFT) && search.cursor > 0) search.cursor--;
    if (IsKeyPressed(KEY_RIGHT) && search.cursor < (int)search.query.size()) search.cursor++;

    if (IsKeyPressed(KEY_ENTER) && !search.matches.empty())
    {
        search.cycle++;
        if (search.cycle >= (int)search.matches.size()) search.cycle = 0;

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
        string before = search.query.substr(0, search.cursor);
        float cursorX = x + 10 + MeasureTextEx(font, before.c_str(), 18, 1).x;
        DrawLineEx({cursorX, y + 8}, {cursorX, y + 26}, 2, RAYWHITE);
    }

    int matches = (int)search.matches.size();
    const char* count = TextFormat("%d match%s", matches, matches == 1 ? "" : "es");
    Vector2 size = MeasureTextEx(font, count, 14, 1);
    DrawTextEx(font, count, {x + w - size.x - 10, y + 9}, 14, 1, Color{150, 200, 150, 255});
}

void drawEditor(Editor& editor, Search& search, Font font, int screenHeight)
{
    vector<string> lines;
    string current;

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
    float bottomLimit = screenHeight - 30.0f;

    for (int i = 0; i < (int)lines.size(); i++)
    {
        float y = top + i * editor.lineHeight();
        if (y + editor.fontSize < 0 || y > screenHeight) continue;
        if (y + editor.fontSize > bottomLimit + 1.0f) continue;

        if (!search.query.empty())
        {
            vector<int> matches = findText(lines[i], search.query);
            for (int pos : matches)
            {
                string before = lines[i].substr(0, pos);
                string matched = lines[i].substr(pos, search.query.size());

                float x = PAD + MeasureTextEx(font, before.c_str(), editor.fontSize, 1).x;
                float width = MeasureTextEx(font, matched.c_str(), editor.fontSize, 1).x;

                DrawRectangle(x, y, width, editor.fontSize, Color{90, 80, 30, 200});
            }
        }

        if (!lines[i].empty())
            DrawTextEx(font, lines[i].c_str(), {PAD, y}, editor.fontSize, 1,
                       Color{220, 222, 230, 255});
    }

    bool cursorVisible = !search.open ? ((int)(GetTime() * 2) % 2 == 0) : true;
    if (cursorVisible)
    {
        int start = editor.lineStart(editor.cursor);
        string before = editor.text.substr(start, editor.cursor - start);
        float x = PAD + MeasureTextEx(font, before.c_str(), editor.fontSize, 1).x;
        float y = top + editor.lineOf(editor.cursor) * editor.lineHeight();
        if (y + editor.fontSize <= bottomLimit + 1.0f && y >= -editor.fontSize)
            DrawLineEx({x, y}, {x, y + editor.fontSize}, 2, RAYWHITE);
    }
}

void drawWords(vector<Word>& words, Search& search, Editor& editor, Font font)
{
    for (int i = 0; i < (int)words.size(); i++)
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

int main()
{
    const int WIDTH = 1000;
    const int HEIGHT = 700;

    InitWindow(WIDTH, HEIGHT, "Loose Letters");
    SetTargetFPS(60);

    Font font = LoadFontEx((getExeDir() + "/Roboto-Regular.ttf").c_str(), 32, NULL, 0);
    if (!IsFontValid(font))
    {
        TraceLog(LOG_ERROR, "Font missing");
        CloseWindow();
        return 1;
    }

    Editor editor;
    Search search;

    float gravityX = 0;
    float gravityY = 9.8f;

    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = {gravityX, gravityY};
    b2WorldId world = b2CreateWorld(&worldDef);

    b2BodyId ground = b2_nullBodyId;
    b2BodyId leftWall = b2_nullBodyId;
    b2BodyId rightWall = b2_nullBodyId;

    createWalls(world, ground, leftWall, rightWall, WIDTH, HEIGHT);

    vector<Word> words;
    bool physicsEnabled = true;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

        if (search.open)
        {
            handleSearch(search, editor, words);
        }
        else
        {
            if (ctrl)
            {
                bool changed = false;

                if (IsKeyPressed(KEY_UP))    { gravityY--; changed = true; }
                if (IsKeyPressed(KEY_DOWN))  { gravityY++; changed = true; }
                if (IsKeyPressed(KEY_LEFT))  { gravityX--; changed = true; }
                if (IsKeyPressed(KEY_RIGHT)) { gravityX++; changed = true; }
                if (IsKeyPressed(KEY_BACKSPACE))
                {
                    gravityX = 0;
                    gravityY = 9.8f;
                    changed = true;
                }

                if (changed) b2World_SetGravity(world, {gravityX, gravityY});
            }

            handleEditor(editor, search, font, world, words, physicsEnabled);
        }

        float buttonWidth = 90;
        float buttonHeight = 30;
        float buttonX = GetScreenWidth() - buttonWidth - 20;
        float buttonY = 20;

        Vector2 mouse = GetMousePosition();
        bool overButton = mouse.x > buttonX && mouse.x < buttonX + buttonWidth &&
                          mouse.y > buttonY && mouse.y < buttonY + buttonHeight;

        if (ctrl && IsKeyPressed(KEY_F))
        {
            search.open = !search.open;
            if (!search.open)
            {
                search.query.clear();
                search.matches.clear();
                search.wordMatches.clear();
                search.cursor = 0;
                search.cycle = -1;
            }
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && overButton)
        {
            search.open = !search.open;
            if (!search.open)
            {
                search.query.clear();
                search.matches.clear();
                search.wordMatches.clear();
                search.cursor = 0;
                search.cycle = -1;
            }
        }

        // Physics toggle button
        float physButtonWidth = 90;
        float physButtonHeight = 30;
        float physButtonX = buttonX - physButtonWidth - 10;
        float physButtonY = 20;
        bool overPhysButton = mouse.x > physButtonX && mouse.x < physButtonX + physButtonWidth &&
                              mouse.y > physButtonY && mouse.y < physButtonY + physButtonHeight;

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && overPhysButton)
        {
            bool newState = !physicsEnabled;
            if (newState)
            {
                applyPhysicsToAllText(editor, world, words, font);
            }
            else
            {
                convertPhysicsToText(editor, world, words, font);
            }
            physicsEnabled = newState;
        }

        // Ctrl+P shortcut for physics toggle
        if (ctrl && IsKeyPressed(KEY_P))
        {
            bool newState = !physicsEnabled;
            if (newState)
            {
                applyPhysicsToAllText(editor, world, words, font);
            }
            else
            {
                convertPhysicsToText(editor, world, words, font);
            }
            physicsEnabled = newState;
        }

        editor.scroll -= GetMouseWheelMove() * 35;
        if (editor.scroll < 0) editor.scroll = 0;

        int lineCount = (int)count(editor.text.begin(), editor.text.end(), '\n') + 1;
        float contentHeight = lineCount * editor.lineHeight();
        float topPad = PAD + (search.open ? 80.0f : 40.0f);
        float usableHeight = GetScreenHeight() - 30 - topPad;
        float maxScroll = max(0.0f, contentHeight - usableHeight);
        if (editor.scroll > maxScroll) editor.scroll = maxScroll;
        
        if (physicsEnabled) b2World_Step(world, dt, 4);

        BeginDrawing();
        ClearBackground(Color{19, 20, 24, 255});

        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();

        DrawText("LOOSE LETTERS", 30, 20, 16, Color{130, 135, 145, 255});

        Color buttonColor = search.open ? Color{40, 70, 130, 255} : Color{60, 90, 150, 255};
        if (overButton && !search.open) buttonColor = Color{80, 120, 190, 255};

        DrawRectangleRounded({buttonX, buttonY, buttonWidth, buttonHeight}, 0.3f, 8, buttonColor);

        Vector2 buttonText = MeasureTextEx(font, "SEARCH", 14, 1);
        DrawTextEx(font, "SEARCH",
                   {buttonX + buttonWidth / 2 - buttonText.x / 2,
                    buttonY + buttonHeight / 2 - buttonText.y / 2},
                   14, 1, RAYWHITE);

        // Physics toggle button
        Color physButtonColor = physicsEnabled ? Color{60, 150, 90, 255} : Color{150, 60, 60, 255};
        if (overPhysButton) physButtonColor = physicsEnabled ? Color{80, 180, 110, 255} : Color{180, 80, 80, 255};
        DrawRectangleRounded({physButtonX, physButtonY, physButtonWidth, physButtonHeight}, 0.3f, 8, physButtonColor);
        Vector2 physButtonText = MeasureTextEx(font, physicsEnabled ? "PHYS ON" : "PHYS OFF", 14, 1);
        DrawTextEx(font, physicsEnabled ? "PHYS ON" : "PHYS OFF",
                   {physButtonX + physButtonWidth / 2 - physButtonText.x / 2,
                    physButtonY + physButtonHeight / 2 - physButtonText.y / 2},
                   14, 1, RAYWHITE);

        if (search.open) drawSearch(search, font, screenWidth);

        float lineY = search.open ? 110 : 70;
        DrawLine(30, lineY, screenWidth - 30, lineY, Color{45, 47, 54, 255});

        drawEditor(editor, search, font, screenHeight);
        drawWords(words, search, editor, font);

        DrawLine(0, screenHeight - 30, screenWidth, screenHeight - 30, Color{45, 47, 54, 255});

        int totalWords = countWords(editor, words);
        DrawText(TextFormat("WORDS: %d", totalWords), 30, screenHeight - 22, 12,
                 Color{130, 135, 145, 255});

        EndDrawing();
    }

    clearWords(world, words);

    if (b2Body_IsValid(ground)) b2DestroyBody(ground);
    if (b2Body_IsValid(leftWall)) b2DestroyBody(leftWall);
    if (b2Body_IsValid(rightWall)) b2DestroyBody(rightWall);

    b2DestroyWorld(world);
    UnloadFont(font);
    CloseWindow();
    return 0;
}