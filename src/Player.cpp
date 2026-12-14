#include "Player.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
// The standing character is 187 px tall in the 256 px cell. 0.85 makes it about 160 game pixels tall (over a fifth of the screen).
// To make the hero bigger or smaller change this number (and Hero::HalfW / Hero::Height in World.h to match).
constexpr float SpriteScale = 0.85f;
const char* heroTexture(int character) {   // animation sheet of each character (Aymen, Ihab, Achraf)
    static const char* const names[] = {"hero_aymen", "hero_ihab", "hero_achraf"};
    return names[std::clamp(character, 0, 2)];
}
}

Player::Player(Assets& assets, int character)
    : animations{Animation(0, 8, 8.f, true), Animation(1, 8, 11.f, true), Animation(2, 8, 15.f, true),
                 Animation(3, 4, 12.f, false), Animation(4, 4, 10.f, true), Animation(5, 4, 20.f, false),
                 Animation(6, 8, 9.f, false)},
      sprite(assets.texture(heroTexture(character))) {
    sprite.setOrigin({Animation::Cell / 2.f, 213.f});   // between the feet
}

void Player::update(const Hero& h, float dt) {
    State next = Idle;
    if (h.dead) next = Death;
    else if (!h.onGround) next = h.vy < 0 ? Jump : Fall;
    else if (std::fabs(h.vx) > 230.f) next = Run;
    else if (std::fabs(h.vx) > 20.f) next = Walk;
    else if (h.landTimer > 0) next = Land;

    if (next != state) { state = next; stateTime = 0; }
    else stateTime += dt;
}

void Player::draw(sf::RenderTarget& target, const Hero& h, float scale) {
    sprite.setTextureRect(animations[state].frame(stateTime));
    sprite.setPosition({h.x, h.y + 1.f});
    const float k = scale * SpriteScale;
    sprite.setScale({h.facingRight ? k : -k, k});
    target.draw(sprite);
}
