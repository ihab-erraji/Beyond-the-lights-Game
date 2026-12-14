#pragma once
#include <SFML/Audio.hpp>
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

enum class Sfx { Hover, Select, Jump, Land, Step, Key, Door, Death, Checkpoint, Complete, Count };

// Sound effects: one sound per event (assets/sounds/<event>_1.wav).
// Two settings, both 0..10 and both saved: the master volume of the game, and the volume of the sound effects.
class Sounds {
public:
    static constexpr int SfxCount = static_cast<int>(Sfx::Count);

    void init(const std::filesystem::path& soundFolder, const std::filesystem::path& configFile);
    void play(Sfx s);
    int volume() const { return vol; }       // master volume, 0..10
    int effects() const { return fx; }       // sound effects, 0..10
    void setVolume(int v);                   // while dragging a slider: changes and saves, no sound
    void setEffects(int v);
    void changeVolume(int direction);        // with the keyboard: +1 / -1, then plays a sample
    void changeEffects(int direction);

    static std::string label(Sfx s);

private:
    void save() const;
    void applyVolume() const;
    static std::string fileName(Sfx s);

    std::vector<sf::SoundBuffer> buffers;
    std::vector<bool> loaded;
    std::vector<std::unique_ptr<sf::Sound>> voices;
    std::filesystem::path configPath;
    int vol = 8, fx = 10;
};
