#pragma once

#include "types.hpp"
#include <string>
#include <vector>

class Font; // forward declaration

void createWalls(b2WorldId world, b2BodyId& ground, b2BodyId& leftWall,
                 b2BodyId& rightWall, int width, int height);

void dropWord(const std::string& text, float x, float y, Font font, Editor& editor,
              b2WorldId world, std::vector<Word>& words);

void clearWords(b2WorldId world, std::vector<Word>& words);

void applyPhysicsToAllText(Editor& editor, b2WorldId world, std::vector<Word>& words, Font font);

void convertPhysicsToText(Editor& editor, b2WorldId world, std::vector<Word>& words, Font font);
