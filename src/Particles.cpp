#include "Particles.h"
#include <cmath>
#include <cstdint>
#include <random>

namespace {
float rnd(float a, float b) {
    static std::mt19937 gen{12345};
    return std::uniform_real_distribution<float>(a, b)(gen);
}
}

void Particles::ambient(int count, float w, float h) {
    worldW = w;
    worldH = h;
    for (int i = 0; i < count; ++i)
        items.push_back({{rnd(0, w), rnd(0, h)}, {rnd(-8, 8), rnd(-16, -4)}, sf::Color::White, rnd(0, 6), 6, rnd(5, 13), true});
}

void Particles::burst(sf::Vector2f at, sf::Color color, int count, float speed) {
    for (int i = 0; i < count; ++i) {
        const float a = rnd(0, 6.283f), s = rnd(speed * 0.2f, speed), life = rnd(0.3f, 0.8f);
        items.push_back({at, {std::cos(a) * s, std::sin(a) * s}, color, life, life, rnd(6, 14), false});
    }
}

void Particles::update(float dt) {
    clock += dt;
    for (auto& p : items) {
        p.pos += p.vel * dt;
        p.life -= dt;
        if (!p.forever) continue;
        p.pos.x += std::sin(clock + p.size) * 6.f * dt;
        if (p.life < 0) p.life += p.maxLife;
        if (p.pos.y < -10) p.pos = {rnd(0, worldW), worldH + 10};
    }
    for (std::size_t i = 0; i < items.size();) {
        if (!items[i].forever && items[i].life <= 0) { items[i] = items.back(); items.pop_back(); }
        else ++i;
    }
}

void Particles::draw(sf::RenderTarget& target, const sf::Texture& glow, sf::Color tint) const {
    sf::Sprite s(glow);
    s.setOrigin({64.f, 64.f});
    const sf::FloatRect view(target.getView().getCenter() - target.getView().getSize() / 2.f, target.getView().getSize());
    for (const auto& p : items) {
        if (!view.contains(p.pos)) continue;
        sf::Color c = p.forever ? tint : p.color;
        const float k = p.forever ? std::sin(3.1416f * p.life / p.maxLife) : p.life / p.maxLife;
        c.a = static_cast<std::uint8_t>(210 * std::fabs(k));
        s.setColor(c);
        s.setPosition(p.pos);
        s.setScale({p.size / 64.f, p.size / 64.f});
        target.draw(s, sf::BlendAdd);
    }
}
