#pragma once

#include "types.hpp"

class Font; // forward declaration

void drawSearch(Search& search, Font font, int width);

void drawEditor(Editor& editor, Search& search, Font font, int screenHeight);

void drawWords(std::vector<Word>& words, Search& search, Editor& editor, Font font);
