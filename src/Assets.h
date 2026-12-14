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
    sf::Font font;            // DejaVu Sans: plain text and all Arabic
    sf::Font display;         // the classic serif of the menus (Latin letters only)
    sf::Font titleFont;       // the heavier serif of the big titles
    sf::Font decorative;      // Cinzel Decorative (optional): the big title of each menu
    bool hasDisplay = false, hasTitle = false, hasDecorative = false;

    void init(const std::filesystem::path& assetsFolder) {
        root = assetsFolder;
        if (!font.openFromFile(root / "fonts" / "DejaVuSans.ttf"))
            throw std::runtime_error("Missing font in " + root.string());
        // Menu items / texts: Cinzel-Regular.ttf.  Big titles: Cinzel-SemiBold.ttf.  Cardo-Bold.ttf is the fallback for both.
        for (const char* name : {"Cinzel-Regular.ttf", "Cardo-Bold.ttf"})
            if (!hasDisplay && std::filesystem::exists(root / "fonts" / name))
                hasDisplay = display.openFromFile(root / "fonts" / name);
        for (const char* name : {"Cinzel-SemiBold.ttf", "Cinzel-Bold.ttf", "Cardo-Bold.ttf"})
            if (!hasTitle && std::filesystem::exists(root / "fonts" / name))
                hasTitle = titleFont.openFromFile(root / "fonts" / name);
        for (const char* name : {"CinzelDecorative-Bold.ttf", "CinzelDecorative-Regular.ttf", "Cinzel-Decorative-Bold.ttf"})
            if (!hasDecorative && std::filesystem::exists(root / "fonts" / name))
                hasDecorative = decorative.openFromFile(root / "fonts" / name);
    }
    const sf::Font& bigTitleFor(const sf::String& text) const {   // SETTINGS, PAUSED ... (decorative when available)
        const sf::Font& f = titleFontFor(text);
        return (&f == &titleFont && hasDecorative) ? decorative : f;
    }
    const sf::Font& titleFontFor(const sf::String& text) const {
        const sf::Font& f = fontFor(text);
        return (&f == &display && hasTitle) ? titleFont : f;
    }
    // The serif font has no Arabic letters, so Arabic text (shaped to presentation forms by Loc::ui) uses DejaVu.
    const sf::Font& fontFor(const sf::String& text) const {
        if (!hasDisplay) return font;
        for (const char32_t c : text.toUtf32())
            if ((c >= 0x0600 && c <= 0x077F) || (c >= 0xFB50 && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF)) return font;
        return display;
    }
    const sf::Texture& texture(const std::string& name) {
        auto it = textures.find(name);
        if (it != textures.end()) return it->second;
        sf::Texture t;
        if (!t.loadFromFile(root / "textures" / (name + ".png")))
            throw std::runtime_error("Missing texture: " + name + " in " + (root / "textures").string() +
                                     "  -  this assets folder is out of date: copy the project's assets folder next to the .exe");
        t.setSmooth(true);
        return textures.emplace(name, std::move(t)).first->second;
    }

private:
    std::map<std::string, sf::Texture> textures;
};
