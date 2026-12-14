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
    // where the title and the first item sit, and the distance between items (call after setItems)
    void setLayout(float title, float first, float step) { titleY = title; firstY = first; gap = step; }
    int selection() const { return selected; }
    void select(int index) { selected = index; }
    void rename(int index, const std::string& label) { items[index] = label; }
    // returns the index of the chosen item, if any
    std::optional<int> handle(const sf::Event& event, const sf::RenderWindow& window, const sf::View& view);
    void draw(sf::RenderTarget& target, const Assets& assets, const std::string& title, float time) const;

private:
    int itemAt(sf::Vector2f point) const;
    bool isBack(int i) const { return items[i] == "BACK"; }   // drawn as the gold BACK plaque
    std::vector<std::string> items;
    std::vector<sf::FloatRect> hitRects;
    int selected = 0;
    float titleY = 160.f, firstY = 320.f, gap = 66.f;
};
