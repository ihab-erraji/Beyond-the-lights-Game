#pragma once
// Languages: English (the source text used all over the code), French and Arabic.
// SFML draws every letter on its own and left-to-right, so Arabic needs two extra steps that live here:
//   1. joining the letters (initial / middle / final forms)   2. reversing the line to right-to-left
#include <SFML/System/String.hpp>
#include <filesystem>
#include <string>

enum class Language { English, French, Arabic };

namespace Loc {
void set(Language language);
Language get();
void load(const std::filesystem::path& file);        // keeps English if the file is missing
void save(const std::filesystem::path& file);

// Translates an English UI text. Unknown texts (numbers, key names...) are returned unchanged.
std::string tr(const std::string& english);

// UTF-8 text -> something sf::Text can draw (shapes and reverses Arabic when needed).
sf::String ui(const std::string& utf8);
}
