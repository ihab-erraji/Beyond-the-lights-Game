#pragma once
#include <SFML/Graphics.hpp>

// One row of a sprite sheet.
class Animation {
public:
    static constexpr int Cell = 256;   // size of one frame in the character sheets (see tools/make_characters_from_sheets.py)
    Animation() = default;
    Animation(int row, int frames, float fps, bool loop);
    sf::IntRect frame(float seconds) const;

private:
    int row = 0, frames = 1;
    float fps = 1;
    bool loop = true;
};
