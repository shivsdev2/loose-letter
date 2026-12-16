#pragma once

#include "types.hpp"
#include <string>
#include <vector>

struct Font; // forward declaration (raylib struct)

void createWalls(b2WorldId world, b2BodyId& ground, b2BodyId& leftWall,
                 b2BodyId& rightWall, int width, int height);

void dropWord(const std::string& text, float x, float y, const Font& font, Editor& editor,
              b2WorldId world, std::vector<Word>& words);

void clearWords(std::vector<Word>& words);

void applyPhysicsToAllText(Editor& editor, b2WorldId world, std::vector<Word>& words, const Font& font);

void convertPhysicsToText(Editor& editor, std::vector<Word>& words);
