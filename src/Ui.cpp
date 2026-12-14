#include "Ui.h"
#include "Localization.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Ui {
namespace {
const sf::Color GoldLine(222, 180, 96);

std::uint8_t byte(float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 255.f)); }

void rect(sf::RenderTarget& t, sf::Vector2f pos, sf::Vector2f size, sf::Color color) {
    sf::RectangleShape r(size);
    r.setPosition(pos);
    r.setFillColor(color);
    t.draw(r);
}

void diamond(sf::RenderTarget& t, sf::Vector2f at, float radius, sf::Color fill, sf::Color line, float lineWidth) {
    sf::CircleShape d(radius, 4);
    d.setOrigin({radius, radius});
    d.setPosition(at);
    d.setFillColor(fill);
    d.setOutlineColor(line);
    d.setOutlineThickness(lineWidth);
    t.draw(d);
}

// A long hexagon with pointed left / right ends (the shape of the plaques and badges).
sf::ConvexShape pointed(const sf::FloatRect& r, float tip) {
    const float x = r.position.x, y = r.position.y, w = r.size.x, h = r.size.y;
    sf::ConvexShape s(6);
    s.setPoint(0, {x, y + h / 2.f});
    s.setPoint(1, {x + tip, y});
    s.setPoint(2, {x + w - tip, y});
    s.setPoint(3, {x + w, y + h / 2.f});
    s.setPoint(4, {x + w - tip, y + h});
    s.setPoint(5, {x + tip, y + h});
    return s;
}
}

void text(sf::RenderTarget& target, const Assets& assets, const std::string& str, unsigned size, sf::Vector2f pos,
          sf::Color color, bool centre, float maxWidth) {
    const sf::String s = Loc::ui(Loc::tr(str));
    sf::Text t(assets.fontFor(s), s, size);
    const sf::FloatRect b = t.getLocalBounds();
    if (maxWidth > 0.f && b.size.x > maxWidth) t.setScale({maxWidth / b.size.x, maxWidth / b.size.x});
    if (centre) t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y});
    t.setPosition(pos);
    t.setFillColor(color);
    t.setOutlineColor(sf::Color(5, 10, 25, 220));
    t.setOutlineThickness(2.f);
    target.draw(t);
}

void textMid(sf::RenderTarget& target, const Assets& assets, const std::string& str, unsigned size, sf::Vector2f pos,
             sf::Color color, float maxWidth) {
    const sf::String s = Loc::ui(Loc::tr(str));
    sf::Text t(assets.fontFor(s), s, size);
    const sf::FloatRect b = t.getLocalBounds();
    if (maxWidth > 0.f && b.size.x > maxWidth) t.setScale({maxWidth / b.size.x, maxWidth / b.size.x});
    t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    t.setPosition(pos);
    t.setFillColor(color);
    t.setOutlineColor(sf::Color(4, 14, 34, 235));
    t.setOutlineThickness(3.f);
    target.draw(t);
}

// Big pale-steel title with a dark outline, a soft shadow, and a gold ornament line underneath.
void title(sf::RenderTarget& target, const Assets& assets, const std::string& str, unsigned size, float centreY, float time) {
    const sf::String s = Loc::ui(Loc::tr(str));
    sf::Text t(size >= 70 ? assets.bigTitleFor(s) : assets.titleFontFor(s), s, size);
    const sf::FloatRect b = t.getLocalBounds();
    const float k = b.size.x > 980.f ? 980.f / b.size.x : 1.f;
    t.setScale({k, k});
    t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    const sf::Vector2f at(640.f, centreY);

    t.setPosition({at.x, at.y + 4.f});                       // shadow
    t.setFillColor(sf::Color(0, 0, 0, 120));
    t.setOutlineColor(sf::Color(0, 0, 0, 120));
    t.setOutlineThickness(5.f);
    target.draw(t);

    t.setPosition(at);                                        // body
    const float glow = 0.5f + 0.5f * std::sin(time * 2.f);
    t.setFillColor(sf::Color(byte(188 + 22 * glow), byte(222 + 10 * glow), 248));
    t.setOutlineColor(sf::Color(10, 28, 58, 245));
    t.setOutlineThickness(4.f);
    target.draw(t);

    t.setPosition({at.x, at.y - 2.f});                       // light edge on top
    t.setFillColor(sf::Color(255, 255, 255, 70));
    t.setOutlineThickness(0.f);
    target.draw(t);

    const float w = std::max(180.f, b.size.x * k * 0.62f);
    const float y = at.y + b.size.y * k / 2.f + 15.f;
    rect(target, {640.f - w / 2.f, y - 1.f}, {w / 2.f - 20.f, 2.f}, GoldLine);
    rect(target, {640.f + 20.f, y - 1.f}, {w / 2.f - 20.f, 2.f}, GoldLine);
    diamond(target, {640.f, y}, 8.f, sf::Color(70, 170, 225), GoldLine, 2.f);
    diamond(target, {640.f - w / 2.f, y}, 3.5f, GoldLine, GoldLine, 0.f);
    diamond(target, {640.f + w / 2.f, y}, 3.5f, GoldLine, GoldLine, 0.f);
}

// Gold-framed blue plaque with pointed ends and a gem on each side (BACK, MENU ...).
void plaque(sf::RenderTarget& target, const Assets& assets, const sf::FloatRect& r, const std::string& label, bool on,
            float time, unsigned size) {
    const float tip = std::min(34.f, r.size.y * 0.55f);
    const float pulse = 0.5f + 0.5f * std::sin(time * 4.f);
    if (on) {                                                  // soft light around the plaque
        sf::ConvexShape glow = pointed({r.position - sf::Vector2f(6.f, 6.f), r.size + sf::Vector2f(12.f, 12.f)}, tip + 6.f);
        glow.setFillColor(sf::Color(255, 210, 120, byte(25 + 25 * pulse)));
        target.draw(glow, sf::BlendAdd);
    }
    sf::ConvexShape outer = pointed(r, tip);
    outer.setFillColor(on ? sf::Color(52, 100, 142, 245) : sf::Color(36, 74, 108, 240));
    outer.setOutlineColor(on ? sf::Color(255, 224, 140) : GoldLine);
    outer.setOutlineThickness(3.f);
    target.draw(outer);
    const float in = std::max(4.f, r.size.y * 0.1f);
    sf::ConvexShape inner = pointed({r.position + sf::Vector2f(in, in), r.size - sf::Vector2f(2.f * in, 2.f * in)}, tip - 2.f);
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(150, 210, 245, 150));
    inner.setOutlineThickness(1.5f);
    target.draw(inner);
    // stone look: light upper half, dark lower edge
    rect(target, {r.position.x + tip, r.position.y + 4.f}, {r.size.x - 2.f * tip, r.size.y * 0.42f}, sf::Color(190, 225, 255, on ? 46 : 30));
    rect(target, {r.position.x + tip, r.position.y + r.size.y * 0.8f}, {r.size.x - 2.f * tip, r.size.y * 0.15f}, sf::Color(0, 10, 30, 60));
    const float gem = std::max(5.f, r.size.y * 0.15f);
    const float cy = r.position.y + r.size.y / 2.f;
    diamond(target, {r.position.x + 1.f, cy}, gem, sf::Color(80, 195, 245), GoldLine, 2.f);
    diamond(target, {r.position.x + r.size.x - 1.f, cy}, gem, sf::Color(80, 195, 245), GoldLine, 2.f);
    textMid(target, assets, label, size, {r.position.x + r.size.x / 2.f, cy - 1.f},
            on ? sf::Color(255, 238, 180) : sf::Color(200, 224, 244), r.size.x - 2.f * tip - 10.f);
}

// Dark translucent board behind dense option lists, so they stay readable on the picture.
void panel(sf::RenderTarget& target, const sf::FloatRect& r) {
    sf::RectangleShape box(r.size);
    box.setPosition(r.position);
    box.setFillColor(sf::Color(4, 12, 28, 95));
    box.setOutlineColor(sf::Color(222, 180, 96, 70));
    box.setOutlineThickness(1.f);
    target.draw(box);
    sf::RectangleShape inner(r.size - sf::Vector2f(12.f, 12.f));
    inner.setPosition(r.position + sf::Vector2f(6.f, 6.f));
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(140, 190, 230, 60));
    inner.setOutlineThickness(1.f);
    target.draw(inner);
}

// Card frame of the character screen: a gold frame with corner plates when chosen, a thin icy one otherwise.
void frame(sf::RenderTarget& target, const sf::FloatRect& r, bool chosen, bool hover, float time) {
    sf::RectangleShape box(r.size);
    box.setPosition(r.position);
    box.setFillColor(chosen ? sf::Color(6, 32, 60, 170) : sf::Color(6, 26, 52, hover ? 135 : 112));
    const sf::Color line = chosen ? sf::Color(226, 180, 90) : hover ? sf::Color(150, 210, 245) : sf::Color(104, 180, 232);
    box.setOutlineColor(line);
    box.setOutlineThickness(chosen ? 5.f : 2.f);
    target.draw(box);
    const float in = chosen ? 9.f : 6.f;
    sf::RectangleShape inner(r.size - sf::Vector2f(2.f * in, 2.f * in));
    inner.setPosition(r.position + sf::Vector2f(in, in));
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(chosen ? sf::Color(176, 134, 64, 210) : sf::Color(line.r, line.g, line.b, 100));
    inner.setOutlineThickness(chosen ? 1.5f : 1.f);
    target.draw(inner);
    // glass sheen
    rect(target, r.position + sf::Vector2f(3.f, 3.f), {r.size.x - 6.f, r.size.y * 0.30f}, sf::Color(190, 225, 255, chosen ? 22 : 14));
    rect(target, {r.position.x + 3.f, r.position.y + r.size.y * 0.82f}, {r.size.x - 6.f, r.size.y * 0.18f - 3.f}, sf::Color(120, 200, 255, 12));

    const float x0 = r.position.x, y0 = r.position.y, x1 = x0 + r.size.x, y1 = y0 + r.size.y;
    for (const float x : {x0, x1})
        for (const float y : {y0, y1}) {
            const float sx = x == x0 ? 1.f : -1.f, sy = y == y0 ? 1.f : -1.f;
            if (chosen) {                                   // gold plate with a gem and two spikes along the edges
                const sf::Color gold(232, 186, 96), dark(150, 108, 44);
                sf::ConvexShape h(3), v(3);
                h.setPoint(0, {x + sx * 20.f, y - sy * 2.f});
                h.setPoint(1, {x + sx * 52.f, y - sy * 2.f});
                h.setPoint(2, {x + sx * 20.f, y + sy * 11.f});
                v.setPoint(0, {x - sx * 2.f, y + sy * 20.f});
                v.setPoint(1, {x - sx * 2.f, y + sy * 52.f});
                v.setPoint(2, {x + sx * 11.f, y + sy * 20.f});
                h.setFillColor(gold); v.setFillColor(gold);
                target.draw(h); target.draw(v);
                sf::RectangleShape plate({24.f, 24.f});
                plate.setOrigin({12.f, 12.f});
                plate.setPosition({x + sx * 9.f, y + sy * 9.f});
                plate.setFillColor(gold);
                plate.setOutlineColor(dark);
                plate.setOutlineThickness(2.f);
                target.draw(plate);
                rect(target, {x + sx * 9.f - 6.f, y + sy * 9.f - 6.f}, {12.f, 12.f}, sf::Color(255, 230, 150));
            } else {                                        // small icy gem and a short bracket
                rect(target, {sx > 0 ? x + 3.f : x - 3.f - 24.f, y - 1.f + sy * 3.f}, {24.f, 2.f}, line);
                rect(target, {x - 1.f + sx * 3.f, sy > 0 ? y + 3.f : y - 3.f - 24.f}, {2.f, 24.f}, line);
                diamond(target, {x + sx * 7.f, y + sy * 7.f}, 6.f, sf::Color(120, 205, 245), line, 1.5f);
            }
        }
    if (chosen) {
        sf::RectangleShape glow(r.size + sf::Vector2f(12.f, 12.f));
        glow.setPosition(r.position - sf::Vector2f(6.f, 6.f));
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 205, 110, byte(28 + 28 * (0.5f + 0.5f * std::sin(time * 3.f)))));
        glow.setOutlineThickness(8.f);
        target.draw(glow, sf::BlendAdd);
    }
}

// The green "SELECTED" pill.
void badge(sf::RenderTarget& target, const Assets& assets, sf::Vector2f c, const std::string& label) {
    const sf::String s = Loc::ui(Loc::tr(label));
    sf::Text probe(assets.fontFor(s), s, 17);
    const float w = std::clamp(probe.getLocalBounds().size.x + 46.f, 124.f, 200.f), h = 28.f;
    // green light streaks on both sides
    for (const float d : {-1.f, 1.f}) {
        const float x = c.x + d * (w / 2.f + 6.f);
        sf::VertexArray streak(sf::PrimitiveType::TriangleStrip, 4);
        const sf::Color on(90, 255, 120, 190), off(90, 255, 120, 0);
        streak[0] = sf::Vertex{{x, c.y - 1.5f}, on};
        streak[1] = sf::Vertex{{x, c.y + 1.5f}, on};
        streak[2] = sf::Vertex{{x + d * 80.f, c.y - 1.5f}, off};
        streak[3] = sf::Vertex{{x + d * 80.f, c.y + 1.5f}, off};
        target.draw(streak, sf::BlendAdd);
    }
    sf::ConvexShape rim = pointed({{c.x - w / 2.f - 4.f, c.y - h / 2.f - 4.f}, {w + 8.f, h + 8.f}}, 15.f);   // thin gold rim
    rim.setFillColor(sf::Color::Transparent);
    rim.setOutlineColor(sf::Color(222, 180, 96, 200));
    rim.setOutlineThickness(1.5f);
    target.draw(rim);
    sf::ConvexShape pill = pointed({{c.x - w / 2.f, c.y - h / 2.f}, {w, h}}, 13.f);
    pill.setFillColor(sf::Color(22, 98, 52, 245));
    pill.setOutlineColor(sf::Color(118, 232, 142));
    pill.setOutlineThickness(2.5f);
    target.draw(pill);
    sf::ConvexShape inner = pointed({{c.x - w / 2.f + 4.f, c.y - h / 2.f + 4.f}, {w - 8.f, h - 8.f}}, 10.f);
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(190, 255, 205, 110));
    inner.setOutlineThickness(1.f);
    target.draw(inner);
    textMid(target, assets, label, 17, c, sf::Color(214, 255, 224), w - 40.f);
}

void ornatePanel(sf::RenderTarget& target, const sf::FloatRect& r, float time) {
    const sf::Color gold(214, 176, 98), blue(120, 190, 235);
    sf::RectangleShape box(r.size);
    box.setPosition(r.position);
    box.setFillColor(sf::Color(6, 20, 42, 150));
    box.setOutlineColor(gold);
    box.setOutlineThickness(3.f);
    target.draw(box);
    sf::RectangleShape inner(r.size - sf::Vector2f(14.f, 14.f));
    inner.setPosition(r.position + sf::Vector2f(7.f, 7.f));
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(blue.r, blue.g, blue.b, 120));
    inner.setOutlineThickness(1.5f);
    target.draw(inner);
    rect(target, r.position + sf::Vector2f(3.f, 3.f), {r.size.x - 6.f, r.size.y * 0.25f}, sf::Color(190, 225, 255, 12));   // frosted sheen
    const float x0 = r.position.x, y0 = r.position.y, x1 = x0 + r.size.x, y1 = y0 + r.size.y, L = 46.f;
    for (const float x : {x0, x1})
        for (const float y : {y0, y1}) {
            const float sx = x == x0 ? 1.f : -1.f, sy = y == y0 ? 1.f : -1.f;
            rect(target, {sx > 0 ? x - 3.f : x + 3.f - L, y - 3.f - (sy > 0 ? 0.f : 3.f) + (sy > 0 ? 0.f : 3.f)}, {L, 6.f}, gold);
            rect(target, {x - 3.f - (sx > 0 ? 0.f : 3.f) + (sx > 0 ? 0.f : 3.f), sy > 0 ? y - 3.f : y + 3.f - L}, {6.f, L}, gold);
            diamond(target, {x + sx * 14.f, y + sy * 14.f}, 8.f, sf::Color(90, 200, 245), sf::Color(255, 224, 140), 2.5f);
        }
    // emblem on the top edge: gem and little wings
    const float cx = r.position.x + r.size.x / 2.f;
    rect(target, {cx - 120.f, y0 - 1.5f}, {90.f, 3.f}, gold);
    rect(target, {cx + 30.f, y0 - 1.5f}, {90.f, 3.f}, gold);
    diamond(target, {cx - 120.f, y0}, 4.f, gold, gold, 0.f);
    diamond(target, {cx + 120.f, y0}, 4.f, gold, gold, 0.f);
    const float glow = 0.5f + 0.5f * std::sin(time * 3.f);
    diamond(target, {cx, y0}, 13.f, sf::Color(70, byte(170 + 40 * glow), 235), sf::Color(255, 224, 140), 3.f);
    diamond(target, {cx, y0}, 5.f, sf::Color(230, 250, 255), sf::Color::Transparent, 0.f);
}

void rowGlow(sf::RenderTarget& target, float x0, float x1, float y0, float y1, float time) {
    const std::uint8_t a = byte(70 + 35 * std::sin(time * 4.f));
    const sf::Color strong(255, 190, 70, a), faint(255, 190, 70, 6);
    sf::VertexArray band(sf::PrimitiveType::TriangleStrip, 4);
    band[0] = sf::Vertex{{x0, y0}, strong};
    band[1] = sf::Vertex{{x0, y1}, strong};
    band[2] = sf::Vertex{{x1, y0}, faint};
    band[3] = sf::Vertex{{x1, y1}, faint};
    target.draw(band, sf::BlendAdd);
    const sf::Color lineA(255, 214, 120, 230), lineB(255, 214, 120, 20);
    for (const float y : {y0, y1 - 2.f}) {
        sf::VertexArray line(sf::PrimitiveType::TriangleStrip, 4);
        line[0] = sf::Vertex{{x0, y}, lineA};
        line[1] = sf::Vertex{{x0, y + 2.f}, lineA};
        line[2] = sf::Vertex{{x1, y}, lineB};
        line[3] = sf::Vertex{{x1, y + 2.f}, lineB};
        target.draw(line);
    }
}

void arrowButton(sf::RenderTarget& target, sf::Vector2f c, int dir, bool on, float time) {
    const float s = on ? 1.2f : 1.f, d = static_cast<float>(dir);
    sf::ConvexShape a(4);
    a.setPoint(0, {c.x + d * 14.f * s, c.y});
    a.setPoint(1, {c.x - d * 10.f * s, c.y - 14.f * s});
    a.setPoint(2, {c.x - d * 4.f * s, c.y});
    a.setPoint(3, {c.x - d * 10.f * s, c.y + 14.f * s});
    a.setFillColor(on ? sf::Color(255, 200, 80) : sf::Color(80, 175, 230));
    a.setOutlineColor(on ? sf::Color(255, 236, 170) : sf::Color(222, 180, 96));
    a.setOutlineThickness(2.f);
    if (on) {
        sf::ConvexShape glow = a;
        glow.setScale({1.5f, 1.5f});
        glow.setOrigin(c);
        glow.setPosition(c);
        glow.setFillColor(sf::Color(255, 190, 70, byte(40 + 30 * std::sin(time * 4.f))));
        glow.setOutlineThickness(0.f);
        target.draw(glow, sf::BlendAdd);
    }
    target.draw(a);
    sf::ConvexShape shine(3);
    shine.setPoint(0, {c.x + d * 9.f * s, c.y});
    shine.setPoint(1, {c.x - d * 6.f * s, c.y - 9.f * s});
    shine.setPoint(2, {c.x - d * 3.f * s, c.y});
    shine.setFillColor(sf::Color(255, 255, 255, 80));
    target.draw(shine);
}

void valueBox(sf::RenderTarget& target, const Assets& assets, const sf::FloatRect& r, const std::string& str, bool on) {
    sf::RectangleShape box(r.size);
    box.setPosition(r.position);
    box.setFillColor(on ? sf::Color(24, 56, 98, 240) : sf::Color(14, 34, 66, 235));
    box.setOutlineColor(on ? sf::Color(255, 214, 120) : sf::Color(200, 168, 100));
    box.setOutlineThickness(on ? 3.f : 2.f);
    target.draw(box);
    sf::RectangleShape inner(r.size - sf::Vector2f(8.f, 8.f));
    inner.setPosition(r.position + sf::Vector2f(4.f, 4.f));
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(130, 190, 235, 130));
    inner.setOutlineThickness(1.f);
    target.draw(inner);
    const float cy = r.position.y + r.size.y / 2.f;
    diamond(target, {r.position.x + 9.f, cy}, 4.f, sf::Color(90, 200, 245), sf::Color(222, 180, 96), 1.5f);
    diamond(target, {r.position.x + r.size.x - 9.f, cy}, 4.f, sf::Color(90, 200, 245), sf::Color(222, 180, 96), 1.5f);
    textMid(target, assets, str, 22, {r.position.x + r.size.x / 2.f, cy}, sf::Color(240, 246, 255), r.size.x - 40.f);
}

void slider(sf::RenderTarget& target, const sf::FloatRect& r, float v, bool on, float time) {
    const float cy = r.position.y + r.size.y / 2.f, kx = r.position.x + std::clamp(v, 0.f, 1.f) * r.size.x;
    sf::RectangleShape track({r.size.x, 12.f});
    track.setPosition({r.position.x, cy - 6.f});
    track.setFillColor(sf::Color(10, 26, 52, 240));
    track.setOutlineColor(on ? sf::Color(255, 214, 120) : sf::Color(200, 168, 100));
    track.setOutlineThickness(2.f);
    target.draw(track);
    rect(target, {r.position.x + 1.f, cy - 5.f}, {std::max(0.f, kx - r.position.x - 1.f), 10.f}, sf::Color(70, 190, 245));
    rect(target, {r.position.x + 1.f, cy - 5.f}, {std::max(0.f, kx - r.position.x - 1.f), 4.f}, sf::Color(190, 240, 255, 150));
    sf::CircleShape glow(20.f);
    glow.setOrigin({20.f, 20.f});
    glow.setPosition({kx, cy});
    glow.setFillColor(sf::Color(90, 200, 255, byte(on ? 55 + 25 * std::sin(time * 4.f) : 30)));
    target.draw(glow, sf::BlendAdd);
    sf::CircleShape knob(12.f);
    knob.setOrigin({12.f, 12.f});
    knob.setPosition({kx, cy});
    knob.setFillColor(sf::Color(70, 170, 235));
    knob.setOutlineColor(sf::Color(236, 196, 110));
    knob.setOutlineThickness(3.f);
    target.draw(knob);
    sf::CircleShape shine(4.f);
    shine.setOrigin({4.f, 4.f});
    shine.setPosition({kx - 3.f, cy - 4.f});
    shine.setFillColor(sf::Color(255, 255, 255, 190));
    target.draw(shine);
}

void speaker(sf::RenderTarget& target, const Assets& assets, sf::Vector2f c, bool loud) {
    const sf::Color col(236, 200, 120);
    rect(target, {c.x - 11.f, c.y - 5.f}, {7.f, 10.f}, col);
    sf::ConvexShape cone(4);
    cone.setPoint(0, {c.x - 4.f, c.y - 5.f});
    cone.setPoint(1, {c.x + 6.f, c.y - 12.f});
    cone.setPoint(2, {c.x + 6.f, c.y + 12.f});
    cone.setPoint(3, {c.x - 4.f, c.y + 5.f});
    cone.setFillColor(col);
    target.draw(cone);
    if (loud) {
        sf::Text waves(assets.font, ")))", 18);
        const sf::FloatRect b = waves.getLocalBounds();
        waves.setOrigin({b.position.x, b.position.y + b.size.y / 2.f});
        waves.setPosition({c.x + 9.f, c.y});
        waves.setFillColor(col);
        target.draw(waves);
    }
}
}
