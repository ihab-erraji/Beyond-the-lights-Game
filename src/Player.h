#pragma once
#include "Animation.h"
#include "Assets.h"
#include "World.h"
#include <array>

// Chooses the right animation for the hero and draws it.
class Player {
public:
    static constexpr int Count_ = 3;   // number of playable characters (textures player_1.png = Aymen, player_2.png = Ihab, player_3.png = Achraf)
    Player(Assets& assets, int character);
    void update(const Hero& hero, float dt);
    void draw(sf::RenderTarget& target, const Hero& hero, float scale = 1.f);

private:
    enum State { Idle, Walk, Run, Jump, Fall, Land, Death, Count };
    std::array<Animation, Count> animations;
    State state = Idle;
    float stateTime = 0;
    sf::Sprite sprite;
};
