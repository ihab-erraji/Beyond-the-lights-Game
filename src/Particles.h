#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

// Soft glowing dots: floating motes in the air and short bursts for jumps, keys, etc.
class Particles {
public:
    void ambient(int count, float width, float height);
    void burst(sf::Vector2f at, sf::Color color, int count, float speed);
    void update(float dt);
    void draw(sf::RenderTarget& target, const sf::Texture& glow, sf::Color tint) const;
    void clear() { items.clear(); }

private:
    struct P { sf::Vector2f pos, vel; sf::Color color; float life, maxLife, size; bool forever; };
    std::vector<P> items;
    float worldW = 1280, worldH = 720, clock = 0;
};
