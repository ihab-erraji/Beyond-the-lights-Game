#pragma once
#include <SFML/Window.hpp>
#include <array>
#include <filesystem>
#include <string>

enum class Action { Left, Right, Run, Jump, Restart, Count };

// Which keys do what. Every action has two slots, and the player can change both.
class Controls {
public:
    static constexpr int Slots = 2;
    static constexpr int ActionCount = static_cast<int>(Action::Count);

    Controls() { reset(); }
    void reset();                                   // factory defaults
    void load(const std::filesystem::path& file);   // silently keeps defaults if the file is missing/bad
    void save(const std::filesystem::path& file) const;

    sf::Keyboard::Key get(Action a, int slot) const { return keys[static_cast<int>(a)][slot]; }
    void set(Action a, int slot, sf::Keyboard::Key key);   // takes the key away from any other action
    bool matches(Action a, sf::Keyboard::Key key) const;   // for key-press events
    bool down(Action a) const;                             // for held keys

    static std::string label(Action a);
    static std::string keyName(sf::Keyboard::Key key);

private:
    std::array<std::array<sf::Keyboard::Key, Slots>, ActionCount> keys;
};
