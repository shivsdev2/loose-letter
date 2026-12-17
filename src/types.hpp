#pragma once

#include "raylib.h"
#include "box2d/box2d.h"
#include <string>
#include <vector>

namespace Constants
{
    constexpr float SCALE = 30.0f;
    constexpr float PAD = 30.0f;
    constexpr float TEXT_LEFT = 86.0f;
    constexpr float LINE_HEIGHT_MULTIPLIER = 1.45f;
    constexpr float WORD_MIN_HALF_WIDTH = 0.2f;
    constexpr float WORD_BOX_HEIGHT = 0.45f;
    constexpr float GROUND_HEIGHT = 0.5f;
    constexpr float WALL_THICKNESS = 0.5f;
    constexpr float WALL_FRICTION = 0.3f;
    constexpr float WALL_RESTITUTION = 0.2f;
    constexpr float GROUND_FRICTION = 0.5f;
    constexpr float GROUND_RESTITUTION = 0.1f;
    constexpr float WORD_DENSITY = 1.0f;
    constexpr float WORD_FRICTION = 0.5f;
    constexpr float WORD_RESTITUTION = 0.1f;
    constexpr float BACKSPACE_INITIAL_DELAY = 0.4f;
    constexpr float BACKSPACE_REPEAT_DELAY = 0.04f;
    constexpr float DELETE_INITIAL_DELAY = 0.4f;
    constexpr float DELETE_REPEAT_DELAY = 0.04f;
    constexpr float FONT_SIZE_MIN = 10.0f;
    constexpr float FONT_SIZE_MAX = 60.0f;
    constexpr float FONT_SIZE_STEP = 2.0f;
    constexpr int FONT_LOAD_SIZE = 96;
    constexpr float FONT_MENU_WIDTH = 280.0f;
    constexpr float FONT_MENU_HEIGHT = 360.0f;
    constexpr float FONT_MENU_ITEM_HEIGHT = 36.0f;
    constexpr float FONT_MENU_SCROLL_SPEED = 30.0f;
    constexpr float ACTION_MENU_WIDTH = 224.0f;
    constexpr float ACTION_MENU_HEIGHT = 136.0f;
    constexpr float ACTION_MENU_ITEM_HEIGHT = 40.0f;
    constexpr float MENU_BUTTON_SIZE = 36.0f;
    constexpr float STATUS_BAR_HEIGHT = 38.0f;
    constexpr float TOP_PADDING = 40.0f;
    constexpr float SEARCH_BAR_EXTRA_PADDING = 40.0f;
    constexpr float LINE_NUMBER_MARGIN = 12.0f;
    constexpr float LINE_NUMBER_FONT_SIZE = 16.0f;
    constexpr float CURSOR_BLINK_RATE = 2.0f;
    constexpr int PHYSICS_SUB_STEPS = 2;
    constexpr float LINE_BREAK_THRESHOLD_MULTIPLIER = 1.0f;
}

struct Word
{
    std::string text;
    b2BodyId body;

    // Cached text width. Rebuilt only when the font or font size changes.
    mutable float cachedWidth = -1.0f;
    mutable float cachedFontSize = -1.0f;
    mutable unsigned int cachedFontId = 0;
};

struct Editor
{
    std::string text;
    int cursor = 0;
    float scroll = 0;
    float fontSize = 26;
    float backspaceRepeatTimer = 0.0f;
    float deleteRepeatTimer = 0.0f;

    float lineHeight() const { return fontSize * Constants::LINE_HEIGHT_MULTIPLIER; }

    int lineStart(int pos) const;
    int lineEnd(int pos) const;
    int lineOf(int pos) const;
    void clampCursor();

    const std::vector<std::string>& lines() const;

    // used by countWords().
    mutable std::string countCacheText;
    mutable size_t countCacheWordCount = 0;
    mutable int countCacheResult = 0;
    mutable bool countCacheValid = false;

private:
    mutable std::vector<std::string> lineCache;
    mutable std::string lineCacheText;
    mutable bool lineCacheValid = false;
};

struct Search
{
    bool open = false;
    std::string query;
    int cursor = 0;
    int cycle = -1;
    std::vector<int> matches;
    std::vector<int> wordMatches;
    std::vector<std::vector<int>> lineMatches;
};

struct FontManager
{
    std::vector<std::string> fontPaths;
    Font currentFont{};
    int currentFontIndex = 0;
    bool ownsFont = false;
    bool showFontMenu = false;
    float fontMenuScroll = 0;

    void loadFonts(const std::string& fontsDir);
    void selectFont(int index);
    void unloadFonts();
    Font getCurrentFont() const;
};
