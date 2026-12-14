#include "Menu.h"
#include "Localization.h"
#include "Ui.h"
#include <cmath>
#include <cstdint>

namespace {
float advance(const sf::Font& font, unsigned size, const sf::String& s) {
    float w = 0.f;
    for (const char32_t c : s.toUtf32()) w += font.getGlyph(c, size, false).advance;
    return w;
}

// One list entry. "Label: ON" gets a green / red value; the selected entry is bigger, brighter and wrapped in ~ ~.
void item(sf::RenderTarget& target, const Assets& assets, const std::string& raw, bool on, float y) {
    const unsigned size = on ? 38u : 32u;
    const sf::Color base = on ? Ui::GoldOn : Ui::GoldOff;
    const std::string tr = Loc::tr(raw);
    const std::size_t cut = tr.rfind(": ");
    const sf::String whole = Loc::ui(on ? "~  " + tr + "  ~" : tr);
    const sf::Font& font = assets.fontFor(whole);
    if (cut == std::string::npos || &font == &assets.font) {   // plain line (Arabic is drawn as one piece)
        Ui::textMid(target, assets, on ? "~  " + tr + "  ~" : tr, size, {640.f, y}, base, 900.f);
        return;
    }
    const std::string value = tr.substr(cut + 2);
    sf::Color vc = base;
    if (value == Loc::tr("ON")) vc = sf::Color(140, 235, 160);
    else if (value == Loc::tr("OFF")) vc = sf::Color(235, 130, 130);
    const sf::String parts[3] = {Loc::ui((on ? "~  " : "") + tr.substr(0, cut + 2)), Loc::ui(value), Loc::ui(on ? "  ~" : "")};
    const sf::Color colors[3] = {base, vc, base};
    const float total = advance(font, size, parts[0]) + advance(font, size, parts[1]) + advance(font, size, parts[2]);
    sf::Text ref(font, whole, size);
    const sf::FloatRect b = ref.getLocalBounds();
    float x = 640.f - total / 2.f;
    for (int i = 0; i < 3; ++i) {
        sf::Text t(font, parts[i], size);
        t.setOrigin({0.f, b.position.y + b.size.y / 2.f});
        t.setPosition({x, y});
        t.setFillColor(colors[i]);
        t.setOutlineColor(sf::Color(4, 20, 34, 235));
        t.setOutlineThickness(3.f);
        target.draw(t);
        x += advance(font, size, parts[i]);
    }
}
}

void Menu::setItems(std::vector<std::string> labels) {
    items = std::move(labels);
    hitRects.clear();
    selected = 0;
    titleY = 160.f; firstY = 320.f; gap = 66.f;
}

int Menu::itemAt(sf::Vector2f p) const {
    if (!hitRects.empty()) {
        for (int i = 0; i < static_cast<int>(hitRects.size()); ++i)
            if (hitRects[i].contains(p)) return i;
        return -1;
    }
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        if (isBack(i)) { if (Ui::BackRect.contains(p)) return i; continue; }
        if (std::fabs(p.x - 640.f) < 300.f && std::fabs(p.y - (firstY + i * gap)) < gap / 2) return i;
    }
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

void Menu::draw(sf::RenderTarget& target, const Assets& assets, const std::string& title, float time) const {
    Ui::title(target, assets, title, 78, titleY, time);
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const bool on = i == selected;
        if (isBack(i)) { Ui::plaque(target, assets, Ui::BackRect, "BACK", on, time); continue; }
        item(target, assets, items[i], on, firstY + i * gap);
    }
}
