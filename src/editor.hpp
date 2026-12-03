#pragma once

#include "types.hpp"
#include <string>

class Font; // forward declaration

void handleEditor(Editor& editor, Search& search, Font font,
                  b2WorldId world, std::vector<Word>& words, bool physicsEnabled);

void handleSearch(Search& search, Editor& editor, std::vector<Word>& words);

void moveVertical(Editor& editor, bool down);

void updateSearch(Search& search, Editor& editor, std::vector<Word>& words);
