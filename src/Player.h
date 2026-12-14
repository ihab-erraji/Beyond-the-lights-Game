#pragma once
#include "Animation.h"
#include "Assets.h"
#include "World.h"
#include <array>

// Chooses the right animation for the hero and draws it.
class Player {
public:
    static constexpr int Count_ = 3;   // number of playable characters (textures hero_aymen.png, hero_ihab.png, hero_achraf.png)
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
