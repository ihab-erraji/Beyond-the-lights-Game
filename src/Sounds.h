#pragma once
#include <SFML/Audio.hpp>
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

enum class Sfx { Hover, Select, Jump, Land, Step, Key, Door, Death, Checkpoint, Complete, Count };

// Sound effects. Each event has 3 variants (assets/sounds/<event>_1..3.wav); the player picks one in Settings.
class Sounds {
public:
    static constexpr int Variants = 3;
    static constexpr int SfxCount = static_cast<int>(Sfx::Count);

    void init(const std::filesystem::path& soundFolder, const std::filesystem::path& configFile);
    void play(Sfx s);                       // plays the chosen variant
    int variant(Sfx s) const { return choice[static_cast<int>(s)]; }
    void changeVariant(Sfx s, int direction);   // +1 / -1, wraps around, then plays it as a preview
    int volume() const { return vol; }          // 0..10
    void changeVolume(int direction);

    static std::string label(Sfx s);

private:
    void save() const;
    void applyVolume() const;
    static std::string fileName(Sfx s);

    std::vector<std::array<sf::SoundBuffer, Variants>> buffers;
    std::vector<std::array<bool, Variants>> loaded;
    std::vector<std::unique_ptr<sf::Sound>> voices;
    std::array<int, SfxCount> choice{};
    std::filesystem::path configPath;
    int vol = 8;
};
