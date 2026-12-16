#include "physics.hpp"
#include "editor.hpp"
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
    shapeDef.material.friction = Constants::GROUND_FRICTION;
    shapeDef.material.restitution = Constants::GROUND_RESTITUTION;

    bodyDef.position = { width / 2.0f / Constants::SCALE, (height - 30) / Constants::SCALE };
    ground = b2CreateBody(world, &bodyDef);
    b2Polygon groundBox = b2MakeBox(width / 2.0f / Constants::SCALE, Constants::GROUND_HEIGHT / Constants::SCALE);
    b2CreatePolygonShape(ground, &shapeDef, &groundBox);

    b2ShapeDef wallDef = b2DefaultShapeDef();
    wallDef.material.friction = Constants::WALL_FRICTION;
    wallDef.material.restitution = Constants::WALL_RESTITUTION;

    bodyDef.position = { Constants::WALL_THICKNESS / Constants::SCALE, height / 2.0f / Constants::SCALE };
    leftWall = b2CreateBody(world, &bodyDef);
    b2Polygon leftBox = b2MakeBox(Constants::WALL_THICKNESS / Constants::SCALE, height / 2.0f / Constants::SCALE);
    b2CreatePolygonShape(leftWall, &wallDef, &leftBox);

    bodyDef.position = { (width - 1) / Constants::SCALE, height / 2.0f / Constants::SCALE };
    rightWall = b2CreateBody(world, &bodyDef);
    b2Polygon rightBox = b2MakeBox(Constants::WALL_THICKNESS / Constants::SCALE, height / 2.0f / Constants::SCALE);
    b2CreatePolygonShape(rightWall, &wallDef, &rightBox);
}

void dropWord(const std::string& text, float x, float y, const Font& font, Editor& editor,
              b2WorldId world, std::vector<Word>& words)
{
    if (text.empty()) return;

    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = { x / Constants::SCALE, y / Constants::SCALE };
    b2BodyId body = b2CreateBody(world, &bodyDef);

    float width = MeasureTextEx(font, text.c_str(), editor.fontSize, 1.0f).x;
    float halfWidth = width / Constants::SCALE / 2.0f;
    if (halfWidth < Constants::WORD_MIN_HALF_WIDTH) halfWidth = Constants::WORD_MIN_HALF_WIDTH;

    b2Polygon box = b2MakeBox(halfWidth, Constants::WORD_BOX_HEIGHT);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = Constants::WORD_DENSITY;
    shapeDef.material.friction = Constants::WORD_FRICTION;
    shapeDef.material.restitution = Constants::WORD_RESTITUTION;
    b2CreatePolygonShape(body, &shapeDef, &box);

    words.push_back({ text, body });
}

void clearWords(std::vector<Word>& words)
{
    for (auto& word : words)
        if (b2Body_IsValid(word.body)) b2DestroyBody(word.body);
    words.clear();
}

void applyPhysicsToAllText(Editor& editor, b2WorldId world, std::vector<Word>& words, const Font& font)
{
    std::vector<std::string> lines = splitLines(editor.text);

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
                float x = Constants::TEXT_LEFT + MeasureTextEx(font, before.c_str(), editor.fontSize, 1.0f).x;
                float y = Constants::PAD + Constants::TOP_PADDING + i * editor.lineHeight();
                dropWord(word, x, y, font, editor, world, words);
            }
        }
    }
    editor.text.clear();
    editor.cursor = 0;
    editor.scroll = 0.0f;
}

void convertPhysicsToText(Editor& editor, std::vector<Word>& words)
{
    if (words.empty()) return;

    std::vector<std::pair<float, std::string>> wordPositions;
    for (auto& word : words)
    {
        if (!b2Body_IsValid(word.body)) continue;
        b2Vec2 pos = b2Body_GetPosition(word.body);
        wordPositions.push_back({ pos.y * Constants::SCALE, word.text });
    }

    std::sort(wordPositions.begin(), wordPositions.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    std::string result;
    float lastY = -1000.0f;
    for (auto& wp : wordPositions)
    {
        if (lastY >= 0 && wp.first - lastY > editor.fontSize * Constants::LINE_BREAK_THRESHOLD_MULTIPLIER)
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

    clearWords(words);
    editor.text = result;
    editor.cursor = static_cast<int>(editor.text.size());
}
