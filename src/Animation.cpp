#include "Animation.h"
#include <algorithm>

Animation::Animation(int r, int n, float f, bool l) : row(r), frames(n), fps(f), loop(l) {}

sf::IntRect Animation::frame(float seconds) const {
    int i = static_cast<int>(seconds * fps);
    i = loop ? i % frames : std::min(i, frames - 1);
    return sf::IntRect({i * Cell, row * Cell}, {Cell, Cell});
}
