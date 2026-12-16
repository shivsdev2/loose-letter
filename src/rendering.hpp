#pragma once

#include "types.hpp"

struct Font; // forward declaration (raylib struct)

void drawSearch(const Search& search, const Font& font, int width);

void drawEditor(const Editor& editor, const Search& search, const Font& font, int screenHeight);

void drawWords(const std::vector<Word>& words, const Search& search, const Editor& editor, const Font& font);
