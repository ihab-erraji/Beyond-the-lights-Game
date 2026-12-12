#pragma once
// Draws a World: parallax background, light shafts, platforms and objects.
#include "Assets.h"
#include "World.h"

class Level {
public:
    explicit Level(Assets& assets) : assets(assets) {}
    // theme is "blue" or "purple"
    // art = true: the picture-based art used inside the stages (the menus keep the procedural look)
    void drawBackground(sf::RenderTarget& target, const std::string& theme, float cameraX, float time, bool art = false);
    void drawObjects(sf::RenderTarget& target, const World& world, float time);
    void drawForeground(sf::RenderTarget& target, const std::string& theme, float cameraX, bool art = false);

private:
    void layer(sf::RenderTarget& target, const std::string& name, float cameraX, float factor, float y = 0,
               sf::Color color = sf::Color::White);
    // a wide picture drawn twice as often, every second copy mirrored, so it repeats without a visible seam
    void artLayer(sf::RenderTarget& target, const std::string& name, float cameraX, float factor, float y = 0);
    void rays(sf::RenderTarget& target, const std::string& theme, float cameraX, float time, float strength);
    void glow(sf::RenderTarget& target, sf::Vector2f at, float radius, sf::Color color);
    Assets& assets;
};
