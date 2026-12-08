#pragma once

#include "raylib.h"
#include "box2d/box2d.h"
#include <string>
#include <vector>

#define SCALE 30.0f
#define PAD 30.0f
#define TEXT_LEFT 86.0f

struct Word
{
    std::string text;
    b2BodyId body;
};

struct Editor
{
    std::string text;
    int cursor = 0;
    float scroll = 0;
    float fontSize = 26;

    float lineHeight() const { return fontSize * 1.45f; }

    int lineStart(int pos) const;
    int lineEnd(int pos) const;
    int lineOf(int pos) const;
    void clampCursor();
};

struct Search
{
    bool open = false;
    std::string query;
    int cursor = 0;
    int cycle = -1;
    std::vector<int> matches;
    std::vector<int> wordMatches;
};

struct FontManager
{
    std::vector<std::string> fontPaths;
    std::vector<Font> fonts;
    int currentFontIndex = 0;
    bool showFontMenu = false;
    float fontMenuScroll = 0;

    void loadFonts(const std::string& fontsDir);
    void unloadFonts();
    Font getCurrentFont() const;
    std::string getCurrentFontName() const;
};
