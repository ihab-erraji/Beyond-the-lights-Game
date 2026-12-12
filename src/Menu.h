#pragma once
#include "Assets.h"
#include <optional>
#include <string>
#include <vector>

// A vertical list of choices, usable with keyboard or mouse.
class Menu {
public:
    void setItems(std::vector<std::string> labels);   // also forgets any custom hit rectangles
    // custom clickable areas (one per item) instead of the default centred list
    void setHitRects(std::vector<sf::FloatRect> rects) { hitRects = std::move(rects); }
    int selection() const { return selected; }
    void select(int index) { selected = index; }
    void rename(int index, const std::string& label) { items[index] = label; }
    // returns the index of the chosen item, if any
    std::optional<int> handle(const sf::Event& event, const sf::RenderWindow& window, const sf::View& view);
    void draw(sf::RenderTarget& target, const sf::Font& font, const std::string& title, float time) const;

private:
    int itemAt(sf::Vector2f point) const;
    std::vector<std::string> items;
    std::vector<sf::FloatRect> hitRects;
    int selected = 0;
};
