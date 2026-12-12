#include "Level.h"
#include <cmath>
#include <cstdint>

namespace {
std::uint8_t byte(float v) { return static_cast<std::uint8_t>(v < 0 ? 0 : v > 255 ? 255 : v); }
}

// A layer is 1600 px wide and repeats. factor 0 = fixed to screen, 1 = moves with the world.
void Level::layer(sf::RenderTarget& target, const std::string& name, float cameraX, float factor, float y, sf::Color color) {
    sf::Sprite s(assets.texture(name));
    s.setColor(color);
    const float left = cameraX - 640.f;
    const float offset = std::fmod(left * factor, 1600.f);
    for (int i = 0; i < 2; ++i) {
        s.setPosition({std::floor(left - offset + i * 1600.f), y});
        target.draw(s);
    }
}

void Level::glow(sf::RenderTarget& target, sf::Vector2f at, float radius, sf::Color color) {
    sf::Sprite s(assets.texture("glow"));
    s.setOrigin({64.f, 64.f});
    s.setPosition(at);
    s.setScale({radius / 64.f, radius / 64.f});
    s.setColor(color);
    target.draw(s, sf::BlendAdd);
}

void Level::artLayer(sf::RenderTarget& target, const std::string& name, float cameraX, float factor, float y) {
    sf::Sprite s(assets.texture(name));
    const float tw = static_cast<float>(assets.texture(name).getSize().x);
    const float left = cameraX - 640.f;
    float p = std::fmod(left * factor, 2.f * tw);
    if (p < 0) p += 2.f * tw;
    for (int j = 0; j < 4; ++j) {
        const float x = std::floor(left - p + j * tw);
        if (x > left + 1280.f || x + tw < left) continue;
        if (j % 2 == 0) { s.setScale({1.f, 1.f}); s.setPosition({x, y}); }
        else { s.setScale({-1.f, 1.f}); s.setPosition({x + tw, y}); }
        target.draw(s);
    }
}

// light falling through openings in the ceiling
void Level::rays(sf::RenderTarget& target, const std::string& theme, float cameraX, float time, float strength) {
    const sf::Color light = theme == "blue" ? sf::Color(170, 225, 255) : sf::Color(215, 160, 255);
    sf::Sprite ray(assets.texture("ray"));
    ray.setOrigin({150.f, 0.f});
    const float left = cameraX - 640.f;
    for (int i = 0; i < 12; ++i) {
        const float x = 250.f + i * 620.f - left * 0.35f;
        if (x < -300 || x > 1580) continue;
        sf::Color c = light;
        c.a = byte((150 + 60 * std::sin(time * 0.8f + i * 2.f)) * strength);
        ray.setColor(c);
        // the purple world is lit from below
        ray.setPosition({left + x, theme == "blue" ? 0.f : 720.f});
        ray.setRotation(sf::degrees(theme == "blue" ? -12.f : 168.f));
        target.draw(ray, sf::BlendAdd);
    }
}

void Level::drawBackground(sf::RenderTarget& target, const std::string& theme, float cameraX, float time, bool art) {
    if (art) {                                    // the whole cave comes from the picture: sky, ruins, waterfalls
        artLayer(target, "art_" + theme + "_bg", cameraX, 0.3f);
        rays(target, theme, cameraX, time, 0.35f);
        return;
    }
    layer(target, theme + "_sky", cameraX, 0.05f);
    layer(target, theme + "_far", cameraX, 0.2f);
    rays(target, theme, cameraX, time, 1.f);

    layer(target, theme + "_mid", cameraX, 0.45f);
    const float left = cameraX - 640.f;

    // waterfalls
    sf::Texture const& water = assets.texture("waterfall");
    sf::Sprite fall(water);
    const int scroll = 255 - static_cast<int>(std::fmod(time * 260.f, 256.f));
    for (int i = 0; i < 5; ++i) {
        const float x = 900.f + i * 1450.f - left * 0.6f;
        if (x < -100 || x > 1300) continue;
        for (int y = -256; y < 720; y += 256) {
            // draw in two pieces so the picture can scroll without a repeating texture
            fall.setTextureRect(sf::IntRect({0, scroll}, {96, 256 - scroll}));
            fall.setPosition({left + x, static_cast<float>(y + 256)});
            target.draw(fall);
            if (scroll > 0) {
                fall.setTextureRect(sf::IntRect({0, 0}, {96, scroll}));
                fall.setPosition({left + x, static_cast<float>(y + 512 - scroll)});
                target.draw(fall);
            }
        }
        glow(target, {left + x + 48, 695}, 90, sf::Color(150, 220, 255, 120));
    }

    layer(target, theme + "_near", cameraX, 0.7f);
}

void Level::drawForeground(sf::RenderTarget& target, const std::string& theme, float cameraX, bool art) {
    if (art) { artLayer(target, "art_" + theme + "_fg", cameraX, 1.15f, -8.f); return; }
    // dark stalactites passing in front of the camera give depth
    sf::Sprite s(assets.texture(theme + "_near"));
    s.setTextureRect(sf::IntRect({0, 0}, {1600, 180}));
    s.setColor(sf::Color(45, 45, 60));
    const float left = cameraX - 640.f;
    const float offset = std::fmod(left * 1.25f + 700.f, 1600.f);
    for (int i = 0; i < 2; ++i) {
        s.setPosition({left - offset + i * 1600.f, -50.f});
        target.draw(s);
    }
}

void Level::drawObjects(sf::RenderTarget& target, const World& w, float time) {
    // spikes
    const sf::Texture& spikeTex = assets.texture("spikes");
    sf::Sprite spike(spikeTex);
    for (const Box& b : w.spikes) {
        for (float x = 0; x < b.w; x += 80.f) {
            const int part = static_cast<int>(std::min(80.f, b.w - x));
            spike.setTextureRect(sf::IntRect({0, 0}, {part, 48}));
            spike.setPosition({b.x + x, b.y + b.h - 48.f});
            target.draw(spike);
        }
    }

    // platforms
    for (const Platform& p : w.platforms) {
        std::string kind;
        if (p.type == PlatformType::Crumble) kind = "crumble";
        else if (p.type == PlatformType::Moving) kind = "move";
        else kind = "solid";

        sf::Sprite s(assets.texture("art_platform_" + kind + "_" + std::to_string(static_cast<int>(p.box.w)) + "x" +
                                    std::to_string(static_cast<int>(p.box.h))));
        sf::Vector2f pos(p.box.x - 24.f, p.box.y - 24.f);
        if (p.crumbleTimer >= 0) pos.x += std::sin(time * 70.f) * 2.5f;
        s.setPosition(pos);
        if (!w.exists(p)) continue;   // a crumbled platform is gone for a while
        target.draw(s);
    }

    // doors
    for (const Door& d : w.doors) {
        sf::Sprite s(assets.texture("art_door"));
        s.setPosition({d.box.x, d.box.y});
        if (d.open) s.setColor(sf::Color(255, 255, 255, 45));
        target.draw(s);
        for (int i = 0; i < d.keysNeeded && !d.open; ++i)   // how many keys it wants
            glow(target, {d.box.x + d.box.w / 2 + (i - (d.keysNeeded - 1) / 2.f) * 18.f, d.box.y + 12}, 11,
                 i < w.keysTaken() ? sf::Color(255, 240, 150) : sf::Color(110, 90, 80));
    }

    // checkpoints
    sf::Sprite flower(assets.texture("checkpoint"));
    for (const Checkpoint& c : w.checkpoints) {
        flower.setTextureRect(sf::IntRect({c.active ? 80 : 0, 0}, {80, 96}));
        flower.setPosition({c.x - 40.f, c.y - 95.f});
        target.draw(flower);
    }

    // keys float up and down
    sf::Sprite key(assets.texture("key"));
    key.setOrigin({32.f, 32.f});
    for (const Key& k : w.keys) {
        if (k.taken) continue;
        key.setPosition({k.x, k.y + std::sin(time * 3.f + k.x) * 5.f});
        target.draw(key);
        glow(target, key.getPosition(), 45, sf::Color(255, 200, 90, 110));
    }

    // the way out
    sf::Sprite portal(assets.texture("portal"));
    const sf::Vector2f centre(w.exit.x + w.exit.w / 2, w.exit.y + w.exit.h / 2);
    portal.setOrigin({80.f, 108.f});
    portal.setPosition(centre);
    target.draw(portal);
    glow(target, centre, 120 + 12 * std::sin(time * 2.f), sf::Color(255, 220, 150, 120));

    if (!w.hero.dead)   // the spirit lights its surroundings
        glow(target, {w.hero.x, w.hero.y - 34}, 105, sf::Color(90, 185, 255, 70));
}
