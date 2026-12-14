#include "Sounds.h"
#include <algorithm>
#include <fstream>

std::string Sounds::label(Sfx s) {
    static const char* names[] = { "Menu: move over item", "Menu: choose item", "Jump", "Landing", "Footsteps", "Collect key",
                                  "Open door", "Fall / death", "Checkpoint", "Stage complete" };
    return names[static_cast<int>(s)];
}

std::string Sounds::fileName(Sfx s) {
    static const char* names[] = { "hover", "select", "jump", "land", "step", "key", "door", "death", "checkpoint", "complete" };
    return names[static_cast<int>(s)];
}

void Sounds::init(const std::filesystem::path& folder, const std::filesystem::path& configFile) {
    configPath = configFile;
    buffers.resize(SfxCount);
    loaded.assign(SfxCount, false);
    for (int s = 0; s < SfxCount; ++s) {
        const auto file = folder / (fileName(static_cast<Sfx>(s)) + "_1.wav");
        loaded[s] = buffers[s].loadFromFile(file);   // a missing file just stays silent
    }

    // new file: "v2 <volume> <effects>";  an old file starts with the volume only (its sound choices are not used any more)
    std::ifstream in(configPath);
    std::string first;
    if (in >> first) {
        if (first == "v2") {
            int v = 8, e = 10;
            if (in >> v >> e) { vol = std::clamp(v, 0, 10); fx = std::clamp(e, 0, 10); }
        }
        else {
            try { vol = std::clamp(std::stoi(first), 0, 10); }
            catch (...) {}
        }
    }
    applyVolume();
}

void Sounds::applyVolume() const { sf::Listener::setGlobalVolume(static_cast<float>(vol) * 10.f); }

void Sounds::save() const {
    std::ofstream out(configPath);
    out << "v2 " << vol << ' ' << fx << '\n';
}

void Sounds::play(Sfx s) {
    const int i = static_cast<int>(s);
    if (i >= static_cast<int>(buffers.size()) || !loaded[i] || fx == 0) return;
    voices.erase(std::remove_if(voices.begin(), voices.end(),
        [](const auto& v) { return v->getStatus() == sf::SoundSource::Status::Stopped; }),
        voices.end());
    if (voices.size() >= 24) return;   // never pile up too many sounds at once
    voices.push_back(std::make_unique<sf::Sound>(buffers[i]));
    voices.back()->setVolume(static_cast<float>(fx) * 10.f);
    voices.back()->play();
}

void Sounds::setVolume(int v) {
    v = std::clamp(v, 0, 10);
    if (v == vol) return;
    vol = v;
    applyVolume();
    save();
}

void Sounds::setEffects(int v) {
    v = std::clamp(v, 0, 10);
    if (v == fx) return;
    fx = v;
    save();
}

void Sounds::changeVolume(int direction) {
    setVolume(vol + direction);
    play(Sfx::Select);
}

void Sounds::changeEffects(int direction) {
    setEffects(fx + direction);
    play(Sfx::Select);
}
