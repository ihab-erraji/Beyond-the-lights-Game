#include "Controls.h"
#include <fstream>
#include <sstream>
#include <vector>

using Kb = sf::Keyboard::Key;

void Controls::reset() {
    const Kb none = Kb::Unknown;
    keys = {{{Kb::A, Kb::Left}, {Kb::D, Kb::Right}, {Kb::LShift, Kb::RShift},
             {Kb::W, Kb::Up}, {Kb::R, none}}};
}

void Controls::set(Action a, int slot, Kb key) {
    for (auto& row : keys)
        for (auto& k : row)
            if (k == key) k = Kb::Unknown;      // one key = one action
    keys[static_cast<int>(a)][slot] = key;
}

bool Controls::matches(Action a, Kb key) const {
    if (key == Kb::Unknown) return false;
    for (Kb k : keys[static_cast<int>(a)])
        if (k == key) return true;
    return false;
}

bool Controls::down(Action a) const {
    for (Kb k : keys[static_cast<int>(a)])
        if (k != Kb::Unknown && sf::Keyboard::isKeyPressed(k)) return true;
    return false;
}

void Controls::save(const std::filesystem::path& file) const {
    std::ofstream out(file);
    for (const auto& row : keys) {
        for (Kb k : row) out << static_cast<int>(k) << ' ';
        out << '\n';
    }
}

void Controls::load(const std::filesystem::path& file) {
    std::ifstream in(file);
    if (!in) return;
    std::vector<int> values;
    for (int v; in >> v;) values.push_back(v);
    if (values.size() == 12) values.erase(values.begin() + 8, values.begin() + 10);   // old file: drop the removed "Switch world" row
    auto loaded = keys;
    std::size_t i = 0;
    for (auto& row : loaded)
        for (Kb& k : row) {
            if (i >= values.size()) return;   // bad file: keep defaults
            const int v = values[i++];
            if (v < -1 || v >= static_cast<int>(sf::Keyboard::KeyCount)) return;
            k = static_cast<Kb>(v);
        }
    keys = loaded;
}

std::string Controls::label(Action a) {
    static const char* names[] = {"Move left", "Move right", "Run", "Jump", "Restart level"};
    return names[static_cast<int>(a)];
}

std::string Controls::keyName(Kb key) {
    const int v = static_cast<int>(key);
    if (v < 0) return "---";
    if (v < 26) return std::string(1, static_cast<char>('A' + v));
    if (v < 36) return std::string(1, static_cast<char>('0' + (v - 26)));
    static const char* rest[] = {
        "Esc", "L-Ctrl", "L-Shift", "L-Alt", "L-Win", "R-Ctrl", "R-Shift", "R-Alt", "R-Win", "Menu",
        "[", "]", ";", ",", ".", "'", "/", "\\", "`", "=", "-",
        "Space", "Enter", "Backspace", "Tab", "PageUp", "PageDown", "End", "Home", "Insert", "Delete",
        "Num +", "Num -", "Num *", "Num /", "Left", "Right", "Up", "Down",
        "Num 0", "Num 1", "Num 2", "Num 3", "Num 4", "Num 5", "Num 6", "Num 7", "Num 8", "Num 9",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "F13", "F14", "F15", "Pause"};
    static_assert(sizeof(rest) / sizeof(rest[0]) + 36 == sf::Keyboard::KeyCount, "key name table is out of date");
    return rest[v - 36];
}
