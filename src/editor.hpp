#pragma once

#include "types.hpp"
#include <string>
#include <vector>

struct Font; // forward declaration (raylib struct)

void handleEditor(Editor& editor, Search& search, const Font& font,
                  b2WorldId world, std::vector<Word>& words, bool physicsEnabled);

void handleSearch(Search& search, Editor& editor, std::vector<Word>& words);

void updateSearch(Search& search, Editor& editor, std::vector<Word>& words);

std::vector<std::string> splitLines(const std::string& text);
