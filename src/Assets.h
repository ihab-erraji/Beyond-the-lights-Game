#pragma once
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>

// Loads each texture once and keeps it alive for the whole game.
class Assets {
public:
    std::filesystem::path root;
    sf::Font font;

    void init(const std::filesystem::path& assetsFolder) {
        root = assetsFolder;
        if (!font.openFromFile(root / "fonts" / "DejaVuSans.ttf"))
            throw std::runtime_error("Missing font in " + root.string());
    }
    const sf::Texture& texture(const std::string& name) {
        auto it = textures.find(name);
        if (it != textures.end()) return it->second;
        sf::Texture t;
        if (!t.loadFromFile(root / "textures" / (name + ".png")))
            throw std::runtime_error("Missing texture: " + name + " (run tools/make_assets.py)");
        t.setSmooth(true);
        return textures.emplace(name, std::move(t)).first->second;
    }

private:
    std::map<std::string, sf::Texture> textures;
};
