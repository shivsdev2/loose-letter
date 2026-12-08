#pragma once

#include "types.hpp"
#include <string>
#include <vector>

std::string getExeDir();

std::vector<int> findText(const std::string& text, const std::string& search);
bool containsText(const std::string& text, const std::string& search);

int countWords(const Editor& editor, const std::vector<Word>& words);
