#include "types.hpp"
#include "utils.hpp"
#include "physics.hpp"
#include "editor.hpp"
#include "rendering.hpp"
#include "font_manager.hpp"

#include "raylib.h"
#include "box2d/box2d.h"
#include <algorithm>

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
    InitWindow(1440, 900, "Loose Letters");
    SetWindowMinSize(800, 600);
    SetTargetFPS(60);

    FontManager fontManager;
    fontManager.loadFonts(getExeDir() + "/fonts");
    Font font = fontManager.getCurrentFont();
    if (!IsFontValid(font))
    {
        TraceLog(LOG_ERROR, "Font missing");
        fontManager.unloadFonts();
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

    int wallWidth = GetScreenWidth();
    int wallHeight = GetScreenHeight();
    createWalls(world, ground, leftWall, rightWall, wallWidth, wallHeight);

    std::vector<Word> words;
    bool physicsEnabled = true;
    bool actionMenuOpen = false;

    auto toggleSearch = [&]()
    {
        search.open = !search.open;
        if (!search.open)
        {
            search.query.clear();
            search.matches.clear();
            search.wordMatches.clear();
            search.lineMatches.clear();
            search.cursor = 0;
            search.cycle = -1;
        }
    };

    auto togglePhysics = [&]()
    {
        const bool newState = !physicsEnabled;
        if (newState)
            applyPhysicsToAllText(editor, world, words, font);
        else
            convertPhysicsToText(editor, words);
        physicsEnabled = newState;
        if (search.open) updateSearch(search, editor, words);
    };

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();
        if (screenWidth != wallWidth || screenHeight != wallHeight)
        {
            createWalls(world, ground, leftWall, rightWall, screenWidth, screenHeight);
            wallWidth = screenWidth;
            wallHeight = screenHeight;
        }

        const Vector2 mouse = GetMousePosition();
        const Rectangle menuButton{static_cast<float>(screenWidth - 54), 18, Constants::MENU_BUTTON_SIZE, Constants::MENU_BUTTON_SIZE};
        const float actionMenuWidth = Constants::ACTION_MENU_WIDTH;
        const float actionMenuHeight = Constants::ACTION_MENU_HEIGHT;
        const float actionMenuX = screenWidth - actionMenuWidth - 20;
        const float actionMenuY = 62;
        const Rectangle actionMenu{actionMenuX, actionMenuY, actionMenuWidth, actionMenuHeight};
        bool fontMenuOpened = false;

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            if (CheckCollisionPointRec(mouse, menuButton))
            {
                actionMenuOpen = !actionMenuOpen;
            }
            else if (actionMenuOpen && CheckCollisionPointRec(mouse, actionMenu))
            {
                int item = -1;
                for (int i = 0; i < 3; i++)
                {
                    const Rectangle itemBounds{
                        actionMenu.x + 7,
                        actionMenu.y + 8 + i * Constants::ACTION_MENU_ITEM_HEIGHT,
                        actionMenu.width - 14,
                        36
                    };
                    if (CheckCollisionPointRec(mouse, itemBounds))
                    {
                        item = i;
                        break;
                    }
                }

                if (item == 0) togglePhysics();
                else if (item == 1) toggleSearch();
                else if (item == 2)
                {
                    fontManager.showFontMenu = true;
                    fontMenuOpened = true;
                }
                actionMenuOpen = false;
            }
            else
            {
                actionMenuOpen = false;
            }
        }

        if (fontManager.showFontMenu && !fontMenuOpened)
            handleFontMenu(fontManager);
        font = fontManager.getCurrentFont();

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

                if (changed)
                {
                    b2World_SetGravity(world, {gravityX, gravityY});
                    // Gravity change does not wake sleeping words. Wake them so they fall.
                    for (auto& word : words)
                        if (b2Body_IsValid(word.body)) b2Body_SetAwake(word.body, true);
                }
            }

            handleEditor(editor, search, font, world, words, physicsEnabled);
        }

        if (ctrl && IsKeyPressed(KEY_F))
            toggleSearch();

        if (ctrl && IsKeyPressed(KEY_P))
            togglePhysics();

        if (!fontManager.showFontMenu)
            editor.scroll -= GetMouseWheelMove() * 35;
        if (editor.scroll < 0) editor.scroll = 0;

        int lineCount = static_cast<int>(std::count(editor.text.begin(), editor.text.end(), '\n')) + 1;
        float contentHeight = lineCount * editor.lineHeight();
        float topPad = Constants::PAD + (search.open ? Constants::SEARCH_BAR_EXTRA_PADDING * 2.0f : Constants::TOP_PADDING);
        float usableHeight = GetScreenHeight() - Constants::STATUS_BAR_HEIGHT - topPad;
        float maxScroll = std::max(0.0f, contentHeight - usableHeight);
        if (editor.scroll > maxScroll) editor.scroll = maxScroll;

        if (physicsEnabled && b2World_GetAwakeBodyCount(world) > 0)
            b2World_Step(world, dt, Constants::PHYSICS_SUB_STEPS);

        BeginDrawing();
        ClearBackground(Color{19, 20, 24, 255});

        DrawTextEx(font, "LOOSE LETTERS", {Constants::PAD, 20}, 18, 1,
                   Color{165, 172, 185, 255});

        const Color menuButtonColor = actionMenuOpen
            ? Color{48, 52, 62, 255} : Color{35, 38, 46, 255};
        DrawRectangleRounded(menuButton, 0.2f, 6, menuButtonColor);
        const float menuCenterX = menuButton.x + menuButton.width / 2;
        const float menuCenterY = menuButton.y + menuButton.height / 2;
        for (int i = -1; i <= 1; i++)
            DrawCircle(static_cast<int>(menuCenterX + i * 7),
                       static_cast<int>(menuCenterY), 2.5f,
                       Color{220, 224, 232, 255});

        if (search.open) drawSearch(search, font, screenWidth);

        float lineY = search.open ? 110 : 70;
        DrawLine(30, lineY, screenWidth - 30, lineY, Color{45, 47, 54, 255});

        drawEditor(editor, search, font, screenHeight);
        drawWords(words, search, editor, font);

        if (actionMenuOpen)
        {
            DrawRectangleRounded(actionMenu, 0.12f, 8, Color{30, 33, 40, 255});
            DrawRectangleRoundedLinesEx(actionMenu, 0.12f, 8, 1,
                                        Color{67, 72, 83, 255});

            const char* labels[] = {
                physicsEnabled ? "Physics: On" : "Physics: Off",
                "Search",
                "Select font"
            };
            for (int i = 0; i < 3; i++)
            {
                const Rectangle itemBounds{
                    actionMenu.x + 7,
                    actionMenu.y + 8 + i * Constants::ACTION_MENU_ITEM_HEIGHT,
                    actionMenu.width - 14,
                    36
                };
                const bool hovered = CheckCollisionPointRec(mouse, itemBounds);
                const Color itemColor = hovered ? Color{48, 53, 64, 255}
                                                : Color{34, 37, 45, 255};
                DrawRectangleRounded(itemBounds, 0.2f, 6, itemColor);
                DrawTextEx(font, labels[i],
                           {itemBounds.x + 14, itemBounds.y + 8}, 16, 1,
                           Color{220, 224, 232, 255});
            }
        }

        drawFontMenu(fontManager, font, screenWidth, screenHeight);

        DrawRectangle(0, screenHeight - Constants::STATUS_BAR_HEIGHT, screenWidth, Constants::STATUS_BAR_HEIGHT, Color{25, 27, 32, 255});
        DrawLine(0, screenHeight - Constants::STATUS_BAR_HEIGHT, screenWidth, screenHeight - Constants::STATUS_BAR_HEIGHT,
                 Color{55, 59, 68, 255});

        int totalWords = countWords(editor, words);
        const char* status = TextFormat("PHYSICS %s   WORDS %d",
                                        physicsEnabled ? "ON" : "OFF", totalWords);
        const Vector2 statusSize = MeasureTextEx(font, status, 14, 1);
        const char* hint = "TYPE TO EDIT   F2/F3 text size   Ctrl+F search   Space drops a word";
        DrawTextEx(font, hint, {Constants::PAD, static_cast<float>(screenHeight - 25)}, 14, 1,
                   Color{145, 149, 158, 255});
        DrawTextEx(font, status,
                   {screenWidth - Constants::PAD - statusSize.x,
                    static_cast<float>(screenHeight - 25)},
                   14, 1, Color{155, 160, 170, 255});

        EndDrawing();
    }

    clearWords(words);

    if (b2Body_IsValid(ground)) b2DestroyBody(ground);
    if (b2Body_IsValid(leftWall)) b2DestroyBody(leftWall);
    if (b2Body_IsValid(rightWall)) b2DestroyBody(rightWall);

    b2DestroyWorld(world);
    fontManager.unloadFonts();
    CloseWindow();
    return 0;
}
