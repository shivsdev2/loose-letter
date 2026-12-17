#include "font_manager.hpp"
#include "raylib.h"
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace
{
bool loadFontFile(const std::string& path, Font& out)
{
    Font font = LoadFontEx(path.c_str(), Constants::FONT_LOAD_SIZE, NULL, 0);
    if (!IsFontValid(font)) return false;
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    out = font;
    return true;
}
}

void FontManager::loadFonts(const std::string& fontsDir)
{
    unloadFonts();

    std::vector<std::filesystem::path> paths;
    try
    {
        for (const auto& entry : std::filesystem::directory_iterator(fontsDir))
        {
            if (!entry.is_regular_file()) continue;

            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (ext == ".ttf" || ext == ".otf")
            {
                paths.push_back(entry.path());
            }
        }
    }
    catch (const std::exception&)
    {
        // Directory doesn't exist or can't be read
    }

    std::sort(paths.begin(), paths.end());

    for (const auto& path : paths)
        fontPaths.push_back(path.string());

    if (fontPaths.empty())
    {
        currentFont = GetFontDefault();
        ownsFont = false;
        currentFontIndex = 0;
        return;
    }

    // Load only the first font now. Other fonts load when the user picks them.
    for (int i = 0; i < static_cast<int>(fontPaths.size()); i++)
    {
        if (loadFontFile(fontPaths[i], currentFont))
        {
            ownsFont = true;
            currentFontIndex = i;
            return;
        }
    }

    currentFont = GetFontDefault();
    ownsFont = false;
    currentFontIndex = 0;
}

void FontManager::selectFont(int index)
{
    if (index < 0 || index >= static_cast<int>(fontPaths.size())) return;
    if (index == currentFontIndex && IsFontValid(currentFont)) return;

    // Unload the old font first to keep peak memory low.
    if (ownsFont)
    {
        UnloadFont(currentFont);
        ownsFont = false;
    }

    if (loadFontFile(fontPaths[index], currentFont))
    {
        ownsFont = true;
    }
    else
    {
        currentFont = GetFontDefault();
    }
    currentFontIndex = index;
}

void FontManager::unloadFonts()
{
    if (ownsFont)
    {
        UnloadFont(currentFont);
    }
    ownsFont = false;
    currentFont = Font{};
    fontPaths.clear();
    currentFontIndex = 0;
    fontMenuScroll = 0;
}

Font FontManager::getCurrentFont() const
{
    if (IsFontValid(currentFont)) return currentFont;
    return GetFontDefault();
}

void handleFontMenu(FontManager& fontManager)
{
    if (!fontManager.showFontMenu) return;

    Vector2 mouse = GetMousePosition();

    float menuWidth = std::min(Constants::FONT_MENU_WIDTH, static_cast<float>(GetScreenWidth() - 60));
    float menuHeight = std::min(Constants::FONT_MENU_HEIGHT, static_cast<float>(GetScreenHeight() - 150));
    float menuX = 30;
    float menuY = 110;
    if (menuY + menuHeight > GetScreenHeight() - 30)
        menuY = GetScreenHeight() - menuHeight - 30;

    fontManager.fontMenuScroll -= GetMouseWheelMove() * Constants::FONT_MENU_SCROLL_SPEED;
    float maxScroll = std::max(0.0f, fontManager.fontPaths.size() * Constants::FONT_MENU_ITEM_HEIGHT - menuHeight + 40);
    if (fontManager.fontMenuScroll < 0) fontManager.fontMenuScroll = 0;
    if (fontManager.fontMenuScroll > maxScroll) fontManager.fontMenuScroll = maxScroll;

    for (int i = 0; i < static_cast<int>(fontManager.fontPaths.size()); i++)
    {
        float itemY = menuY + 42 + i * Constants::FONT_MENU_ITEM_HEIGHT - fontManager.fontMenuScroll;
        if (itemY >= menuY + 38 && itemY <= menuY + menuHeight - 10)
        {
            bool hover = mouse.x >= menuX && mouse.x <= menuX + menuWidth &&
                         mouse.y >= itemY && mouse.y <= itemY + 32;

            if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                fontManager.selectFont(i);
                fontManager.showFontMenu = false;
                break;
            }
        }
    }

    bool overMenu = mouse.x >= menuX && mouse.x <= menuX + menuWidth &&
                    mouse.y >= menuY && mouse.y <= menuY + menuHeight;
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && !overMenu)
    {
        fontManager.showFontMenu = false;
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        fontManager.showFontMenu = false;
    }
}

void drawFontMenu(FontManager& fontManager, const Font& currentFont, int screenWidth, int screenHeight)
{
    if (!fontManager.showFontMenu) return;

    float menuWidth = std::min(Constants::FONT_MENU_WIDTH, static_cast<float>(screenWidth - 60));
    float menuHeight = std::min(Constants::FONT_MENU_HEIGHT, static_cast<float>(screenHeight - 150));
    float menuX = 30;
    float menuY = 110;
    if (menuY + menuHeight > screenHeight - 30)
        menuY = screenHeight - menuHeight - 30;

    DrawRectangleRounded({menuX, menuY, menuWidth, menuHeight}, 0.1f, 8, Color{30, 32, 38, 255});
    DrawRectangleRoundedLinesEx({menuX, menuY, menuWidth, menuHeight}, 0.1f, 8, 2, Color{60, 64, 74, 255});

    DrawTextEx(currentFont, "SELECT FONT", {menuX + 15, menuY + 12}, 20, 1, Color{200, 200, 210, 255});

    for (int i = 0; i < static_cast<int>(fontManager.fontPaths.size()); i++)
    {
        float itemY = menuY + 42 + i * Constants::FONT_MENU_ITEM_HEIGHT - fontManager.fontMenuScroll;
        if (itemY < menuY + 38 || itemY > menuY + menuHeight - 40) continue;

        bool isCurrent = (i == fontManager.currentFontIndex);
        bool hover = GetMousePosition().x >= menuX && GetMousePosition().x <= menuX + menuWidth &&
                     GetMousePosition().y >= itemY && GetMousePosition().y <= itemY + 28;

        Color bgColor = isCurrent ? Color{60, 100, 180, 255} : (hover ? Color{50, 55, 65, 255} : Color{40, 44, 52, 255});
        Color textColor = isCurrent ? RAYWHITE : Color{220, 222, 230, 255};

        DrawRectangleRounded({menuX + 5, itemY, menuWidth - 10, 32}, 0.3f, 8, bgColor);

        std::string name = fontManager.fontPaths[i];
        size_t pos = name.find_last_of("/\\");
        if (pos != std::string::npos) name = name.substr(pos + 1);
        size_t dot = name.find_last_of('.');
        if (dot != std::string::npos) name = name.substr(0, dot);

        DrawTextEx(currentFont, name.c_str(), {menuX + 15, itemY + 7}, 17, 1, textColor);

        if (isCurrent)
        {
            DrawTextEx(currentFont, "\u2713", {menuX + menuWidth - 30, itemY + 7}, 17, 1, Color{150, 200, 150, 255});
        }
    }
}
