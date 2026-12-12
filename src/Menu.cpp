#include "Menu.h"
#include "Localization.h"
#include <cmath>
#include <cstdint>

namespace {
constexpr float FirstY = 320.f, Gap = 66.f;

void centred(sf::RenderTarget& target, const sf::Font& font, const std::string& str, unsigned size,
             float y, sf::Color color) {
    sf::Text text(font, Loc::ui(Loc::tr(str)), size);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    text.setPosition({640.f, y});
    text.setFillColor(color);
    text.setOutlineColor(sf::Color(10, 25, 50, 220));
    text.setOutlineThickness(3.f);
    target.draw(text);
}
}

void Menu::setItems(std::vector<std::string> labels) {
    items = std::move(labels);
    hitRects.clear();
    selected = 0;
}

int Menu::itemAt(sf::Vector2f p) const {
    if (!hitRects.empty()) {
        for (int i = 0; i < static_cast<int>(hitRects.size()); ++i)
            if (hitRects[i].contains(p)) return i;
        return -1;
    }
    for (int i = 0; i < static_cast<int>(items.size()); ++i)
        if (std::fabs(p.x - 640.f) < 300.f && std::fabs(p.y - (FirstY + i * Gap)) < Gap / 2) return i;
    return -1;
}

std::optional<int> Menu::handle(const sf::Event& event, const sf::RenderWindow& window, const sf::View& view) {
    const int n = static_cast<int>(items.size());
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W) selected = (selected + n - 1) % n;
        if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S) selected = (selected + 1) % n;
        if (key->code == sf::Keyboard::Key::Enter) return selected;
    }
    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        const int i = itemAt(window.mapPixelToCoords(move->position, view));
        if (i >= 0) selected = i;
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        const int i = itemAt(window.mapPixelToCoords(click->position, view));
        if (i >= 0 && click->button == sf::Mouse::Button::Left) return i;
    }
    return std::nullopt;
}

void Menu::draw(sf::RenderTarget& target, const sf::Font& font, const std::string& title, float time) const {
    const auto pulse = static_cast<std::uint8_t>(225 + 30 * std::sin(time * 2.f));
    centred(target, font, title, 70, 160.f, sf::Color(pulse, 245, 255));
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const bool on = i == selected;
        centred(target, font, on ? "~  " + items[i] + "  ~" : items[i], on ? 34u : 28u, FirstY + i * Gap,
                on ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240));
    }
}
