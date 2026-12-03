#include "types.hpp"
#include "utils.hpp"
#include "physics.hpp"
#include "editor.hpp"
#include "rendering.hpp"

#include "raylib.h"
#include "box2d/box2d.h"
#include <algorithm>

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

    std::vector<Word> words;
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
        }        float buttonWidth = 90;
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

        int lineCount = static_cast<int>(std::count(editor.text.begin(), editor.text.end(), '\n')) + 1;
        float contentHeight = lineCount * editor.lineHeight();
        float topPad = PAD + (search.open ? 80.0f : 40.0f);
        float usableHeight = GetScreenHeight() - 30 - topPad;
        float maxScroll = std::max(0.0f, contentHeight - usableHeight);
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