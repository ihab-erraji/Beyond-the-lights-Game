#pragma once
#include "Assets.h"
#include <SFML/Graphics.hpp>
#include <string>

// The look shared by every menu: classic serif font, gold lettering, ornate frames and the BACK plaque.
namespace Ui {
inline const sf::FloatRect BackRect({513.f, 598.f}, {254.f, 62.f});   // the BACK plaque is always here
inline const sf::Color GoldOn(255, 206, 112), GoldOff(228, 214, 176), Hint(205, 215, 228);

// top-anchored text (centre = centred on pos.x); maxWidth > 0 shrinks long (translated) text to fit
void text(sf::RenderTarget& target, const Assets& assets, const std::string& str, unsigned size, sf::Vector2f pos,
          sf::Color color, bool centre = false, float maxWidth = 0.f);
// text centred on pos both ways
void textMid(sf::RenderTarget& target, const Assets& assets, const std::string& str, unsigned size, sf::Vector2f pos,
             sf::Color color, float maxWidth = 0.f);
void title(sf::RenderTarget& target, const Assets& assets, const std::string& str, unsigned size, float centreY, float time);
void plaque(sf::RenderTarget& target, const Assets& assets, const sf::FloatRect& rect, const std::string& label, bool on,
            float time, unsigned size = 40);
void panel(sf::RenderTarget& target, const sf::FloatRect& rect);
void frame(sf::RenderTarget& target, const sf::FloatRect& rect, bool chosen, bool hover, float time);
// ---- Sounds-style option rows ----
void ornatePanel(sf::RenderTarget& target, const sf::FloatRect& rect, float time);   // frosted glass, gold frame, corner filigree, top emblem
void rowGlow(sf::RenderTarget& target, float x0, float x1, float y0, float y1, float time); // amber banner of the selected row
void arrowButton(sf::RenderTarget& target, sf::Vector2f centre, int dir, bool on, float time); // jewel arrow, dir -1 = left, +1 = right
void valueBox(sf::RenderTarget& target, const Assets& assets, const sf::FloatRect& rect, const std::string& str, bool on);
void slider(sf::RenderTarget& target, const sf::FloatRect& rect, float value01, bool on, float time);
void speaker(sf::RenderTarget& target, const Assets& assets, sf::Vector2f centre, bool loud);
void badge(sf::RenderTarget& target, const Assets& assets, sf::Vector2f centre, const std::string& label);
}
