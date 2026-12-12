#include "Sounds.h"
#include <algorithm>
#include <fstream>

std::string Sounds::label(Sfx s) {
    static const char* names[] = {"Menu: move over item", "Menu: choose item", "Jump", "Landing", "Footsteps", "Collect key",
                                  "Open door", "Fall / death", "Checkpoint", "Stage complete"};
    return names[static_cast<int>(s)];
}

std::string Sounds::fileName(Sfx s) {
    static const char* names[] = {"hover", "select", "jump", "land", "step", "key", "door", "death", "checkpoint", "complete"};
    return names[static_cast<int>(s)];
}

void Sounds::init(const std::filesystem::path& folder, const std::filesystem::path& configFile) {
    configPath = configFile;
    buffers.resize(SfxCount);
    loaded.resize(SfxCount);
    for (int s = 0; s < SfxCount; ++s)
        for (int v = 0; v < Variants; ++v) {
            const auto file = folder / (fileName(static_cast<Sfx>(s)) + "_" + std::to_string(v + 1) + ".wav");
            loaded[s][v] = buffers[s][v].loadFromFile(file);   // a missing file just stays silent
        }

    std::ifstream in(configPath);
    int v = 0, c[SfxCount] = {};
    bool ok = static_cast<bool>(in >> v);
    std::vector<int> saved;
    for (int x; ok && in >> x;) saved.push_back(x);
    if (saved.size() == SfxCount + 1) saved.erase(saved.begin() + 7);   // old file: drop the removed "switch" sound
    ok = ok && saved.size() >= static_cast<std::size_t>(SfxCount);
    for (int i = 0; ok && i < SfxCount; ++i) c[i] = saved[i];
    if (ok && v >= 0 && v <= 10) {
        vol = v;
        for (int i = 0; i < SfxCount; ++i) choice[i] = std::clamp(c[i], 0, Variants - 1);
    }
    applyVolume();
}

void Sounds::applyVolume() const { sf::Listener::setGlobalVolume(static_cast<float>(vol) * 10.f); }

void Sounds::save() const {
    std::ofstream out(configPath);
    out << vol << '\n';
    for (int c : choice) out << c << ' ';
    out << '\n';
}

void Sounds::play(Sfx s) {
    const int i = static_cast<int>(s);
    if (i >= static_cast<int>(buffers.size()) || !loaded[i][choice[i]]) return;
    voices.erase(std::remove_if(voices.begin(), voices.end(),
                                [](const auto& v) { return v->getStatus() == sf::SoundSource::Status::Stopped; }),
                 voices.end());
    if (voices.size() >= 24) return;   // never pile up too many sounds at once
    voices.push_back(std::make_unique<sf::Sound>(buffers[i][choice[i]]));
    voices.back()->play();
}

void Sounds::changeVariant(Sfx s, int direction) {
    int& c = choice[static_cast<int>(s)];
    c = (c + direction + Variants) % Variants;
    save();
    play(s);
}

void Sounds::changeVolume(int direction) {
    vol = std::clamp(vol + direction, 0, 10);
    applyVolume();
    save();
    play(Sfx::Select);
}
