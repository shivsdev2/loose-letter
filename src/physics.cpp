#include "physics.hpp"
#include "raylib.h"
#include <algorithm>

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

void dropWord(const std::string& text, float x, float y, Font font, Editor& editor,
              b2WorldId world, std::vector<Word>& words)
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

void clearWords(b2WorldId world, std::vector<Word>& words)
{
    for (auto& word : words)
        if (b2Body_IsValid(word.body)) b2DestroyBody(word.body);
    words.clear();
}

void applyPhysicsToAllText(Editor& editor, b2WorldId world, std::vector<Word>& words, Font font)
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

    for (int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        std::string line = lines[i];
        int pos = 0;
        while (pos < static_cast<int>(line.size()))
        {
            while (pos < static_cast<int>(line.size()) && (line[pos] == ' ' || line[pos] == '\t')) pos++;
            if (pos >= static_cast<int>(line.size())) break;
            int start = pos;
            while (pos < static_cast<int>(line.size()) && line[pos] != ' ' && line[pos] != '\t') pos++;
            std::string word = line.substr(start, pos - start);
            if (!word.empty())
            {
                std::string before = line.substr(0, start);
                float x = TEXT_LEFT + MeasureTextEx(font, before.c_str(), editor.fontSize, 1.0f).x;
                float y = PAD + 40.0f + i * editor.lineHeight();
                dropWord(word, x, y, font, editor, world, words);
            }
        }
    }
    editor.text.clear();
    editor.cursor = 0;
    editor.scroll = 0.0f;
}

void convertPhysicsToText(Editor& editor, b2WorldId world, std::vector<Word>& words, Font font)
{
    (void)world;
    (void)font;

    if (words.empty()) return;

    std::vector<std::pair<float, std::string>> wordPositions;
    for (auto& word : words)
    {
        if (!b2Body_IsValid(word.body)) continue;
        b2Vec2 pos = b2Body_GetPosition(word.body);
        wordPositions.push_back({ pos.y * SCALE, word.text });
    }

    std::sort(wordPositions.begin(), wordPositions.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    std::string result;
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
    editor.cursor = static_cast<int>(editor.text.size());
}
