#include "Game.h"
#include "Localization.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <system_error>
#include <fstream>
#include <stdexcept>

namespace {
using Kb = sf::Keyboard::Key;
bool down(Kb k) { return sf::Keyboard::isKeyPressed(k); }
std::uint8_t alpha(float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.f, 1.f) * 255.f); }

// Saved data lives in a per-user folder (%APPDATA%\\BelowTheLight on Windows), so it survives rebuilds and "clean".
// If that folder cannot be created, the old behaviour (next to the .exe) is used.
std::filesystem::path saveFolder(const std::filesystem::path& fallback) {
    namespace fs = std::filesystem;
    fs::path dir;
#ifdef _WIN32
    char* buf = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&buf, &len, "APPDATA") == 0 && buf) { dir = fs::path(buf) / "BelowTheLight"; std::free(buf); }
#else
    if (const char* x = std::getenv("XDG_DATA_HOME")) dir = fs::path(x) / "BelowTheLight";
    else if (const char* h = std::getenv("HOME")) dir = fs::path(h) / ".local" / "share" / "BelowTheLight";
#endif
    std::error_code ec;
    if (!dir.empty()) {
        fs::create_directories(dir, ec);
        if (!ec && fs::is_directory(dir, ec)) return dir;
    }
    return fallback;
}

// Copies the .cfg files saved by older versions (next to the .exe) into the save folder, once.
void migrateOldSaves(const std::filesystem::path& from, const std::filesystem::path& to) {
    namespace fs = std::filesystem;
    if (from == to) return;
    for (const char* name : {"controls.cfg", "sounds.cfg", "language.cfg", "graphics.cfg", "character.cfg", "progress.cfg"}) {
        std::error_code ec;
        if (fs::exists(from / name, ec) && !fs::exists(to / name, ec))
            fs::copy_file(from / name, to / name, ec);
    }
}
}

Game::Game(const std::filesystem::path& assetsFolder)
    : camera(sf::FloatRect({0.f, 0.f}, {1280.f, 720.f})),
      hud(sf::FloatRect({0.f, 0.f}, {1280.f, 720.f})),
      level(assets) {
    assets.init(assetsFolder);
    const std::filesystem::path exeFolder = assetsFolder.parent_path();
    const std::filesystem::path dir = saveFolder(exeFolder);
    migrateOldSaves(exeFolder, dir);
    settingsFile = dir / "settings.cfg";
    controlsFile = dir / "controls.cfg";
    controls.load(controlsFile);
    sounds.init(assetsFolder / "sounds", dir / "sounds.cfg");
    // which character the player picked last time
    characterFile = dir / "character.cfg";
    {
        std::ifstream in(characterFile);
        int c = 0;
        if (in >> c && c >= 0 && c < Player::Count_) character = c;
    }
    progressFile = dir / "progress.cfg";
    {
        std::ifstream in(progressFile);
        int a = 1;
        if (in >> a) unlocked = std::clamp(a, 1, StageCount);
    }
    quiz.setHistoryFile((dir / "quiz_history.cfg").string());
    quiz.load((assetsFolder / "questions.txt").string());   // no file = no questions: the gate just opens
    player = std::make_unique<Player>(assets, character);

    // resolutions offered in Settings > Graphics: the common ones plus this monitor's own size
    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    resolutions = {{800, 600}, {1024, 768}, {1280, 720}, {1366, 768}, {1600, 900}, {1920, 1080}, desktop};
    std::sort(resolutions.begin(), resolutions.end(), [](sf::Vector2u a, sf::Vector2u b) {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });
    resolutions.erase(std::unique(resolutions.begin(), resolutions.end()), resolutions.end());
    fpsLimits = {-1, 30, 60, 90, 120, 144, 165, 240, 0};   // VSync first (the default), Unlimited last
    resIndex = 0;
    for (std::size_t i = 0; i < resolutions.size(); ++i)
        if (resolutions[i].x == 1280) resIndex = static_cast<int>(i);   // default 1280 x 720
    languageFile = dir / "language.cfg";
    Loc::load(languageFile);
    graphicsFile = dir / "graphics.cfg";
    {
        std::ifstream in(graphicsFile);
        int m = 0, r = 0;
        if (in >> m >> r && m >= 0 && m <= 2 && r >= 0 && r < static_cast<int>(resolutions.size())) {
            displayMode = m;
            resIndex = r;
            int f = 0, showInt = 0;   // older graphics.cfg files have only the two numbers above
            if (in >> f >> showInt) {
                static const int oldFps[] = {-1, 30, 60, 90, 120, 144, 165, 240, 0};   // meaning of the old index
                if (f >= 0 && f < 9) fpsValue = oldFps[f];
                showFps = showInt != 0;
            }
        }
    }
    loadSettings();   // settings.cfg (newest format) overrides the old separate files
    player = std::make_unique<Player>(assets, character);
    openWindow();
    showMainMenu();
}

void Game::loadSettings() {
    std::ifstream in(settingsFile);
    std::string key;
    int v = 0, resW = 0, resH = 0;
    while (in >> key >> v) {
        if (key == "display" && v >= 0 && v <= 2) displayMode = v;
        else if (key == "res_w") resW = v;
        else if (key == "res_h") resH = v;
        else if (key == "fps" && (v == -1 || v == 0 || (v >= 10 && v <= 1000))) fpsValue = v;
        else if (key == "show_fps") showFps = v != 0;
        else if (key == "particles") showParticles = v != 0;
        else if (key == "character" && v >= 0 && v < Player::Count_) character = v;
        else if (key == "unlocked_a") unlocked = std::clamp(v, 1, StageCount);
    }
    for (std::size_t i = 0; i < resolutions.size(); ++i)
        if (static_cast<int>(resolutions[i].x) == resW && static_cast<int>(resolutions[i].y) == resH) resIndex = static_cast<int>(i);
}

// One file with everything the player chose: graphics, FPS, particles, character and unlocked stages.
void Game::saveSettings() const {
    std::ofstream out(settingsFile);
    out << "display " << displayMode << '\n'
        << "res_w " << resolutions[resIndex].x << '\n'
        << "res_h " << resolutions[resIndex].y << '\n'
        << "fps " << fpsValue << '\n'
        << "show_fps " << (showFps ? 1 : 0) << '\n'
        << "particles " << (showParticles ? 1 : 0) << '\n'
        << "character " << character << '\n'
        << "unlocked_a " << unlocked << '\n';
}

void Game::openWindow() {
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    sf::Vector2u size = resolutions[resIndex];
    if (displayMode == 0) {        // a window can never be bigger than the screen: shrink it to fit
        size.x = std::min(size.x, desktop.size.x);
        size.y = std::min(size.y, desktop.size.y > 100 ? desktop.size.y - 90 : desktop.size.y);   // room for title bar + taskbar
    }
    if (displayMode == 1) {            // borderless: a window without frame that covers the whole screen
        window.create(desktop, "BELOW THE LIGHT", sf::Style::None, sf::State::Windowed);
        window.setPosition({0, 0});
    } else if (displayMode == 2) {     // exclusive fullscreen at the chosen resolution
        sf::VideoMode mode(size, desktop.bitsPerPixel);
        if (!mode.isValid()) mode = desktop;   // the monitor does not support it: use its own size
        window.create(mode, "BELOW THE LIGHT", sf::State::Fullscreen);
    } else {
        window.create(sf::VideoMode(size), "BELOW THE LIGHT", sf::Style::Default, sf::State::Windowed);
    }
    window.setKeyRepeatEnabled(false);
    applyFramerate();
}

// VSync and the frame-rate cap must not be used together: VSync -> no cap, otherwise cap (0 = unlimited)
void Game::applyFramerate() {
    const int limit = fpsValue;
    window.setVerticalSyncEnabled(limit < 0);
    window.setFramerateLimit(limit > 0 ? static_cast<unsigned>(limit) : 0u);
}

// The four buttons of the arch menu picture (assets/art/main_menu.png), in game coordinates.
namespace {
const sf::FloatRect MenuButtons[4] = {{{468.f, 231.f}, {341.f, 84.f}}, {{478.f, 323.f}, {324.f, 73.f}},
                                      {{478.f, 403.f}, {324.f, 75.f}}, {{481.f, 486.f}, {318.f, 74.f}}};
const sf::Color ButtonColors[4] = {{90, 210, 255}, {160, 120, 255}, {90, 170, 255}, {255, 90, 110}};
constexpr float LabelX = 674.f;   // the labels of the main menu sit right of the icons
}

void Game::showMainMenu() {
    settingsFromPause = false;
    screen = Screen::MainMenu;
    menu.setItems({"Play", "Characters", "Settings", "Exit"});
    menu.setHitRects({MenuButtons[0], MenuButtons[1], MenuButtons[2], MenuButtons[3]});
    particles.clear();
    particles.ambient(70, 1280, 720);
    camera.setCenter({640.f, 360.f});
    fade = 1;
}

void Game::showSettings() {
    screen = Screen::Settings;
    menu.setItems({"GRAPHICS",
                   particlesLabel(), "CONTROLS", "SOUNDS", "LANGUAGE", "BACK"});
    fade = 0.6f;
}

void Game::saveProgress() const {
    saveSettings();
}

void Game::finishStage() {
    sounds.play(Sfx::Complete);
    screen = Screen::Complete;
    if (stage + 1 < StageCount) {
        unlocked = std::max(unlocked, stage + 2);
        saveProgress();
        pauseMenu.setItems({"NEXT STAGE", "MAIN MENU"});
    } else pauseMenu.setItems({"MAIN MENU"});
}

// ---- The gate question ----
namespace {
constexpr float QPanelX = 120.f, QPanelY = 40.f, QPanelW = 1040.f, QPanelH = 650.f;
constexpr float QTextX = 170.f, QTextW = 940.f, QLineH = 30.f, QButtonH = 50.f, QButtonGap = 10.f;
constexpr unsigned QTextSize = 24;
}

// Splits text into lines that fit maxWidth (explicit \n are kept).
std::vector<std::string> Game::wrapLines(const std::string& str, unsigned size, float maxWidth) const {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= str.size()) {
        std::size_t end = str.find('\n', start);
        if (end == std::string::npos) end = str.size();
        const std::string para = str.substr(start, end - start);
        std::string current;
        std::size_t i = 0;
        while (i < para.size()) {
            std::size_t j = para.find(' ', i);
            if (j == std::string::npos) j = para.size();
            const std::string word = para.substr(i, j - i);
            const std::string trial = current.empty() ? word : current + ' ' + word;
            sf::Text t(assets.font, sf::String::fromUtf8(trial.begin(), trial.end()), size);
            if (!current.empty() && t.getLocalBounds().size.x > maxWidth) { lines.push_back(current); current = word; }
            else current = trial;
            i = j + 1;
        }
        lines.push_back(current);
        start = end + 1;
    }
    return lines;
}

sf::FloatRect Game::questionButton(int i) const {
    const float top = QPanelY + 100.f + static_cast<float>(questionLines.size()) * QLineH + 24.f;
    return sf::FloatRect({QTextX, top + static_cast<float>(i) * (QButtonH + QButtonGap)}, {QTextW, QButtonH});
}

void Game::openQuestion() {
    if (quiz.empty()) { finishStage(); return; }
    question = quiz.draw();
    questionLines = wrapLines(question.text, QTextSize, QTextW);
    questionSel = 0;
    questionAnswer = -1;
    input = Input{};
    screen = Screen::Question;
    sounds.play(Sfx::Checkpoint);
}

void Game::answerQuestion(int option) {
    if (questionAnswer >= 0 || option < 0 || option >= static_cast<int>(question.options.size())) return;
    questionAnswer = option;
    questionSel = option;
    sounds.play(option == question.correct ? Sfx::Key : Sfx::Death);
}

void Game::continueAfterQuestion() {
    sounds.play(Sfx::Select);
    if (questionAnswer == question.correct) finishStage();
    else startStage(stage);     // wrong answer: the stage restarts from the very beginning
}

void Game::handleQuestionKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard::Key;
    const int n = static_cast<int>(question.options.size());
    if (questionAnswer >= 0) {   // feedback is showing
        if (key == K::Enter || key == K::Space || key == K::Escape) continueAfterQuestion();
        return;
    }
    if (key == K::Escape) return;   // the question cannot be skipped
    if (key == K::Up || key == K::W) { questionSel = (questionSel + n - 1) % n; sounds.play(Sfx::Hover); }
    else if (key == K::Down || key == K::S) { questionSel = (questionSel + 1) % n; sounds.play(Sfx::Hover); }
    else if (key == K::Enter) answerQuestion(questionSel);
    else if (key >= K::Num1 && key <= K::Num5) answerQuestion(static_cast<int>(key) - static_cast<int>(K::Num1));
    else if (key >= K::Numpad1 && key <= K::Numpad5) answerQuestion(static_cast<int>(key) - static_cast<int>(K::Numpad1));
}

void Game::handleQuestionMouse(const sf::Event& event) {
    const int n = static_cast<int>(question.options.size());
    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        if (questionAnswer >= 0) return;
        const sf::Vector2f p = window.mapPixelToCoords(move->position, hud);
        for (int i = 0; i < n; ++i)
            if (questionButton(i).contains(p) && questionSel != i) { questionSel = i; sounds.play(Sfx::Hover); }
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button != sf::Mouse::Button::Left) return;
        if (questionAnswer >= 0) { continueAfterQuestion(); return; }
        const sf::Vector2f p = window.mapPixelToCoords(click->position, hud);
        for (int i = 0; i < n; ++i)
            if (questionButton(i).contains(p)) { answerQuestion(i); return; }
    }
}

void Game::drawQuestion() {
    sf::RectangleShape veil({1280.f, 720.f});
    veil.setFillColor(sf::Color(3, 8, 20, 190));
    window.draw(veil);
    sf::RectangleShape panel({QPanelW, QPanelH});
    panel.setPosition({QPanelX, QPanelY});
    panel.setFillColor(sf::Color(8, 20, 46, 240));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(sf::Color(255, 232, 160));
    window.draw(panel);

    text(Loc::tr("GATE QUESTION") + "  -  OOP  -  " + Loc::tr("STAGE") + " " + std::to_string(stage + 1), 26, {640.f, QPanelY + 18.f}, sf::Color(255, 232, 160), true);

    auto raw = [&](const std::string& str, unsigned size, sf::Vector2f pos, sf::Color color, float maxWidth) {
        sf::Text t(assets.font, sf::String::fromUtf8(str.begin(), str.end()), size);
        const float w = t.getLocalBounds().size.x;
        if (maxWidth > 0 && w > maxWidth) t.setScale({maxWidth / w, maxWidth / w});
        t.setPosition(pos);
        t.setFillColor(color);
        window.draw(t);
    };
    for (std::size_t i = 0; i < questionLines.size(); ++i)
        raw(questionLines[i], QTextSize, {QTextX, QPanelY + 80.f + static_cast<float>(i) * QLineH}, sf::Color(235, 248, 255), 0.f);

    static const char* const letters[] = {"A", "B", "C", "D", "E"};
    for (int i = 0; i < static_cast<int>(question.options.size()); ++i) {
        const sf::FloatRect r = questionButton(i);
        const bool answered = questionAnswer >= 0, sel = questionSel == i;
        sf::Color fill = sel ? sf::Color(60, 90, 130, 235) : sf::Color(14, 32, 64, 230);
        sf::Color line = sel ? sf::Color(255, 232, 160) : sf::Color(100, 140, 180);
        if (answered && i == question.correct) { fill = sf::Color(30, 100, 60, 240); line = sf::Color(150, 255, 170); }
        else if (answered && i == questionAnswer) { fill = sf::Color(120, 30, 40, 240); line = sf::Color(255, 120, 130); }
        sf::RectangleShape box(r.size);
        box.setPosition(r.position);
        box.setFillColor(fill);
        box.setOutlineThickness(2.f);
        box.setOutlineColor(line);
        window.draw(box);
        raw(std::string(letters[i]) + ")", 24, {r.position.x + 16.f, r.position.y + 9.f}, sf::Color(255, 232, 160), 0.f);
        raw(question.options[i], 22, {r.position.x + 64.f, r.position.y + 12.f}, sf::Color::White, r.size.x - 84.f);
    }

    const float msgY = QPanelY + QPanelH - 44.f;
    if (questionAnswer < 0)
        text("Choose with the mouse or keys 1-4 / Up-Down + Enter", 18, {640.f, msgY}, sf::Color(150, 185, 215), true);
    else if (questionAnswer == question.correct)
        text("Correct!  The gate opens  -  click or press Enter", 24, {640.f, msgY - 4.f}, sf::Color(150, 255, 170), true);
    else
        text("Wrong answer.  The stage restarts from the beginning  -  click or press Enter", 20, {640.f, msgY}, sf::Color(255, 150, 160), true);
}

void Game::showStages() {
    screen = Screen::StageSelect;
    std::vector<std::string> items;
    for (int i = 0; i < StageCount; ++i)
        items.push_back(Loc::tr("STAGE") + " " + std::to_string(i + 1) + (i < unlocked ? "" : "   (" + Loc::tr("LOCKED") + ")"));
    items.push_back("BACK");
    menu.setItems(items);
    menu.select(std::min(unlocked, StageCount) - 1);   // the newest unlocked stage
    fade = 0.6f;
}

void Game::startStage(int stageIndex) {
    stage = stageIndex;
    const std::string file = "explore" + std::to_string(stageIndex + 1) + ".txt";
    if (!world.load((assets.root / "levels" / file).string()))
        throw std::runtime_error("Cannot load level " + file);
    particles.clear();
    particles.ambient(static_cast<int>(world.width / 28), world.width, world.height);
    player = std::make_unique<Player>(assets, character);
    input = Input{};
    accumulator = flash = 0;
    screen = Screen::Playing;
    updateCamera(0, true);
    fade = 1;
}

void Game::choose(int item) {
    if (screen == Screen::MainMenu) {
        if (item == 0) { showStages(); }
        else if (item == 1) showCharacters();
        else if (item == 2) showSettings();
        else window.close();
    } else if (screen == Screen::StageSelect) {
        if (item >= StageCount) showMainMenu();
        else if (item < unlocked) startStage(item);
        else sounds.play(Sfx::Hover);   // still locked
    } else if (screen == Screen::Settings) {
        if (item == 0) showGraphics();
        else if (item == 1) {
            showParticles = !showParticles;
            saveSettings();
            menu.rename(1, particlesLabel());
        } else if (item == 2) showControls();
        else if (item == 3) showSounds();
        else if (item == 4) showLanguage();
        else leaveSettings();
    } else if (screen == Screen::Language) {
        if (item <= 2) {                        // English / Français / العربية: applies at once
            Loc::set(static_cast<Language>(item));
            Loc::save(languageFile);
        } else showSettings();
    }
}

void Game::pauseGame() {
    screen = Screen::Paused;
    pauseMenu.setItems({"CONTINUE", "RESTART", "SETTINGS", "MAIN MENU"});
}

// BACK from Settings: return to the game's pause menu if we came from there, otherwise to the main menu.
void Game::leaveSettings() {
    if (settingsFromPause) {
        settingsFromPause = false;
        pauseGame();
    } else { showMainMenu(); menu.select(2); }
}

void Game::pauseChoice(int item) {
    if (screen == Screen::Complete) {
        if (item == 0 && stage + 1 < StageCount) startStage(stage + 1);   // NEXT STAGE
        else showMainMenu();
        return;
    }
    if (item == 0) screen = Screen::Playing;
    else if (item == 1) startStage(stage);
    else if (item == 2) { settingsFromPause = true; showSettings(); }
    else showMainMenu();
}

std::string Game::particlesLabel() const {
    return Loc::tr("Particles") + ": " + Loc::tr(showParticles ? "ON" : "OFF");
}

// Each language is always written in its own language so anyone can find theirs.
void Game::showLanguage() {
    screen = Screen::Language;
    menu.setItems({"English", "Fran\xC3\xA7" "ais", "\xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9", "BACK"});
    menu.select(static_cast<int>(Loc::get()));
    fade = 0.6f;
}

void Game::showControls() {
    screen = Screen::Controls;
    ctlRow = ctlSlot = 0;
    listening = false;
    fade = 0.6f;
}

// Rows 0..5 are actions, then "reset to defaults", then "back".
void Game::handleControlsKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard::Key;
    const int rows = Controls::ActionCount + 2;
    if (listening) {
        if (key != K::Escape) {                  // Esc cancels
            controls.set(static_cast<Action>(ctlRow), ctlSlot, key);
            controls.save(controlsFile);
            sounds.play(Sfx::Select);
        }
        listening = false;
        return;
    }
    if (key == K::Escape) { showSettings(); return; }
    if (key == K::Up) { ctlRow = (ctlRow + rows - 1) % rows; sounds.play(Sfx::Hover); }
    if (key == K::Down) { ctlRow = (ctlRow + 1) % rows; sounds.play(Sfx::Hover); }
    if (key == K::Left || key == K::Right) ctlSlot = 1 - ctlSlot;
    if (key == K::Delete && ctlRow < Controls::ActionCount) {   // clear the slot
        controls.set(static_cast<Action>(ctlRow), ctlSlot, K::Unknown);
        controls.save(controlsFile);
    }
    if (key == K::Enter) {
        sounds.play(Sfx::Select);
        if (ctlRow < Controls::ActionCount) listening = true;
        else if (ctlRow == Controls::ActionCount) { controls.reset(); controls.save(controlsFile); }
        else showSettings();
    }
}

// Which row / slot is under the mouse? slot is -1 when the pointer is not over a key box.
bool Game::controlsHit(sf::Vector2f p, int& row, int& slot) const {
    const int rows = Controls::ActionCount + 2;
    for (int r = 0; r < rows; ++r) {
        const float y = 150.f + r * 62.f;
        if (p.y < y - 8.f || p.y > y + 50.f) continue;
        row = r;
        slot = -1;
        if (r < Controls::ActionCount) {
            if (p.x < 300.f || p.x > 1100.f) return false;
            for (int s = 0; s < Controls::Slots; ++s)
                if (p.x >= 690.f + s * 200.f && p.x <= 860.f + s * 200.f) slot = s;
            return true;
        }
        return std::fabs(p.x - 640.f) < 220.f;   // reset / back buttons
    }
    return false;
}

void Game::handleControlsMouse(const sf::Event& event) {
    int row = 0, slot = -1;
    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        if (listening) return;
        if (controlsHit(window.mapPixelToCoords(move->position, hud), row, slot)) {
            ctlRow = row;
            if (slot >= 0) ctlSlot = slot;
        }
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        const bool hit = controlsHit(window.mapPixelToCoords(click->position, hud), row, slot);
        if (listening) {                          // clicking elsewhere cancels; clicking another key box moves there
            listening = false;
            if (!(hit && slot >= 0 && click->button == sf::Mouse::Button::Left)) return;
        }
        if (!hit) return;
        ctlRow = row;
        if (slot >= 0) ctlSlot = slot;
        if (row < Controls::ActionCount) {
            if (slot < 0) return;
            sounds.play(Sfx::Select);
            if (click->button == sf::Mouse::Button::Left) listening = true;
            else if (click->button == sf::Mouse::Button::Right) {   // right click clears
                controls.set(static_cast<Action>(row), slot, sf::Keyboard::Key::Unknown);
                controls.save(controlsFile);
            }
        } else if (click->button == sf::Mouse::Button::Left) {
            if (row == Controls::ActionCount) { controls.reset(); controls.save(controlsFile); }
            else showSettings();
        }
    }
}

// ---- Settings > Graphics: display mode and resolution, applied with the APPLY button ----
std::string Game::modeName(int mode) const {
    static const char* names[] = {"Windowed", "Borderless fullscreen", "Fullscreen"};
    return names[mode];
}

std::string Game::resolutionName(int i) const {
    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    std::string name = std::to_string(resolutions[i].x) + " x " + std::to_string(resolutions[i].y);
    if (resolutions[i] == desktop) name += "  " + Loc::tr("(your screen)");
    else if (resolutions[i].x > desktop.x || resolutions[i].y > desktop.y) name += "  " + Loc::tr("(bigger than screen)");
    return name;
}

void Game::showGraphics() {
    screen = Screen::Graphics;
    pendMode = displayMode;
    pendRes = resIndex;
    gfxRow = 0;
    fade = 0.6f;
}

void Game::saveGraphics() const {
    saveSettings();
}

void Game::applyGraphics() {
    displayMode = pendMode;
    resIndex = pendRes;
    openWindow();
    saveGraphics();
    fade = 0.5f;
}

std::string Game::fpsLimitName() const {
    if (fpsEditing) return fpsBuffer + ((static_cast<int>(time * 2.f) % 2 == 0) ? "_" : " ") + " FPS";
    const int v = fpsValue;
    if (v < 0) return Loc::tr("VSync");
    if (v == 0) return Loc::tr("Unlimited");
    return std::to_string(v) + " FPS";
}

// y position of a row on the Graphics screen
float Game::graphicsRowY(int r) const {
    if (r < 4) return 185.f + r * 66.f;
    return 470.f + (r - 4) * 56.f;
}

// Arrows move through the presets (VSync, 30, 60 ... Unlimited); from a custom value to the next preset above / below it.
void Game::stepFps(int dir) {
    auto rank = [](int v) { return v < 0 ? -1 : v == 0 ? 1000000 : v; };
    const int cur = rank(fpsValue), n = static_cast<int>(fpsLimits.size());
    int next = fpsLimits[dir > 0 ? 0 : n - 1];   // wraps around
    if (dir > 0) { for (int v : fpsLimits) if (rank(v) > cur) { next = v; break; } }
    else { for (int i = n - 1; i >= 0; --i) if (rank(fpsLimits[i]) < cur) { next = fpsLimits[i]; break; } }
    fpsValue = next;
    applyFramerate();
    saveSettings();
}

void Game::startFpsEdit() { fpsEditing = true; fpsBuffer.clear(); }

// Any number: 10..1000 is a frame-rate cap, 0 = unlimited. Applied and saved at once.
void Game::commitFps() {
    fpsEditing = false;
    if (fpsBuffer.empty()) return;
    const long v = std::stol(fpsBuffer);
    fpsValue = v == 0 ? 0 : static_cast<int>(std::clamp(v, 10L, 1000L));
    applyFramerate();
    saveSettings();
}

void Game::changeGraphics(int row, int dir) {
    if (row == 0) pendMode = (pendMode + dir + 3) % 3;
    else if (row == 1) pendRes = (pendRes + dir + static_cast<int>(resolutions.size())) % static_cast<int>(resolutions.size());
    else if (row == 2) {            // FPS limit: takes effect immediately
        stepFps(dir);
    } else if (row == 3) {          // Show FPS: on / off, immediately
        showFps = !showFps;
        saveSettings();
    }
    sounds.play(Sfx::Hover);
}

// rows: 0 display mode, 1 resolution, 2 FPS limit, 3 show FPS, 4 apply, 5 back
void Game::handleGraphicsKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard::Key;
    int digit = -1;
    if (key >= K::Num0 && key <= K::Num9) digit = static_cast<int>(key) - static_cast<int>(K::Num0);
    else if (key >= K::Numpad0 && key <= K::Numpad9) digit = static_cast<int>(key) - static_cast<int>(K::Numpad0);
    if (fpsEditing) {                 // typing a custom FPS value
        if (digit >= 0) { if (fpsBuffer.size() < 4) fpsBuffer += static_cast<char>('0' + digit); }
        else if (key == K::Backspace) { if (!fpsBuffer.empty()) fpsBuffer.pop_back(); }
        else if (key == K::Enter) { commitFps(); sounds.play(Sfx::Select); }
        else if (key == K::Escape) fpsEditing = false;
        return;
    }
    if (digit >= 0 && gfxRow == 2) { startFpsEdit(); fpsBuffer += static_cast<char>('0' + digit); return; }
    if (key == K::Escape) { showSettings(); return; }
    if (key == K::Up) { gfxRow = (gfxRow + 5) % 6; sounds.play(Sfx::Hover); }
    if (key == K::Down) { gfxRow = (gfxRow + 1) % 6; sounds.play(Sfx::Hover); }
    if (key == K::Left) changeGraphics(gfxRow, -1);
    if (key == K::Right) changeGraphics(gfxRow, 1);
    if (key == K::Enter) {
        sounds.play(Sfx::Select);
        if (gfxRow == 4) applyGraphics();
        else if (gfxRow == 5) showSettings();
        else if (gfxRow == 2) startFpsEdit();
        else changeGraphics(gfxRow, 1);
    }
}

bool Game::graphicsHit(sf::Vector2f p, int& row, int& part) const {
    for (int r = 0; r < 6; ++r) {
        const float y = graphicsRowY(r);
        if (p.y < y - 6.f || p.y > y + 48.f) continue;
        row = r;
        part = -1;
        if (r >= 4) return std::fabs(p.x - 640.f) < 200.f;
        if (p.x >= 620.f && p.x <= 680.f) part = 0;
        else if (p.x > 680.f && p.x < 1020.f) part = 1;
        else if (p.x >= 1020.f && p.x <= 1080.f) part = 2;
        return p.x > 200.f && p.x < 1100.f;
    }
    return false;
}

void Game::handleGraphicsMouse(const sf::Event& event) {
    int row = 0, part = -1;
    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        if (graphicsHit(window.mapPixelToCoords(move->position, hud), row, part)) gfxRow = row;
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button != sf::Mouse::Button::Left) return;
        const bool hit = graphicsHit(window.mapPixelToCoords(click->position, hud), row, part);
        if (fpsEditing && !(hit && row == 2 && part == 1)) commitFps();   // clicking elsewhere confirms the typed value
        if (!hit) return;
        gfxRow = row;
        sounds.play(Sfx::Select);
        if (row == 4) applyGraphics();
        else if (row == 5) showSettings();
        else if (row == 2 && part == 1) { if (!fpsEditing) startFpsEdit(); }   // click the value: type any number
        else if (part == 0) changeGraphics(row, -1);
        else if (part >= 1) changeGraphics(row, 1);   // the name or the ">" arrow: next value
    }
}

void Game::drawGraphics() {
    text("GRAPHICS", 52, {640.f, 70.f}, sf::Color(235, 248, 255), true);
    const bool borderless = pendMode == 1;
    for (int r = 0; r < 6; ++r) {
        const float y = graphicsRowY(r);
        const bool on = r == gfxRow;
        const sf::Color col = on ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240);
        if (r >= 4) {
            const std::string label = r == 4 ? "APPLY" : "BACK";
            text(on ? "~  " + label + "  ~" : label, 30, {640.f, y}, col, true);
            continue;
        }
        static const char* labels[] = {"Display mode", "Resolution", "FPS limit", "Show FPS"};
        text(labels[r], 28, {230.f, y}, col);
        sf::RectangleShape box({460.f, 46.f});
        box.setPosition({620.f, y - 4.f});
        box.setFillColor(on ? sf::Color(60, 90, 130, 230) : sf::Color(10, 25, 50, 170));
        box.setOutlineThickness(on ? 3.f : 1.f);
        box.setOutlineColor(on ? sf::Color(255, 232, 160) : sf::Color(100, 140, 180));
        window.draw(box);
        std::string value = r == 0 ? modeName(pendMode) : r == 1 ? resolutionName(pendRes)
                          : r == 2 ? fpsLimitName() : (showFps ? "ON" : "OFF");
        if (r == 1 && borderless) value = "screen size";
        text("<", 28, {650.f, y - 2.f}, sf::Color::White, true);
        text(value, 24, {850.f, y + 4.f}, borderless && r == 1 ? sf::Color(150, 170, 190) : sf::Color::White, true);
        text(">", 28, {1050.f, y - 2.f}, sf::Color::White, true);
    }
    const bool changed = pendMode != displayMode || pendRes != resIndex;
    if (fpsEditing)
        text("Type any number from 10 to 1000 (0 = unlimited), then press Enter", 20, {640.f, 600.f}, sf::Color(255, 232, 160), true);
    else
        text(changed ? "Press APPLY to use the new settings" : "Current settings are applied", 20, {640.f, 600.f},
             changed ? sf::Color(255, 232, 160) : sf::Color(150, 185, 215), true);
    text("The picture keeps its 16:9 shape (black bars on other shapes). Sizes bigger than your screen are shrunk to fit.", 16, {640.f, 636.f},
         sf::Color(150, 185, 215), true);
    text("Up/Down: choose    Left/Right: change    FPS: click the value or type a number    Esc: back", 17, {640.f, 692.f}, sf::Color(150, 185, 215), true);
}

// ---- Settings > Sounds: pick one of 3 variants per event (rows 0..10), then volume and back ----
void Game::showSounds() {
    screen = Screen::SoundSettings;
    sndRow = 0;
    fade = 0.6f;
}

namespace {
constexpr float SndTop = 88.f, SndGap = 44.f;
}

void Game::handleSoundsKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard::Key;
    const int rows = Sounds::SfxCount + 2, volumeRow = Sounds::SfxCount;
    if (key == K::Escape) { showSettings(); return; }
    if (key == K::Up) { sndRow = (sndRow + rows - 1) % rows; sounds.play(Sfx::Hover); }
    if (key == K::Down) { sndRow = (sndRow + 1) % rows; sounds.play(Sfx::Hover); }
    const int dir = key == K::Right ? 1 : key == K::Left ? -1 : 0;
    if (dir != 0) {
        if (sndRow < volumeRow) sounds.changeVariant(static_cast<Sfx>(sndRow), dir);
        else if (sndRow == volumeRow) sounds.changeVolume(dir);
    }
    if (key == K::Enter) {
        if (sndRow < volumeRow) sounds.play(static_cast<Sfx>(sndRow));   // listen again
        else if (sndRow == volumeRow) sounds.play(Sfx::Select);
        else { sounds.play(Sfx::Select); showSettings(); }
    }
}

// part: 0 = "<" arrow, 1 = the name (click to listen), 2 = ">" arrow, -1 = elsewhere on the row
bool Game::soundsHit(sf::Vector2f p, int& row, int& part) const {
    const int rows = Sounds::SfxCount + 2;
    for (int r = 0; r < rows; ++r) {
        const float y = SndTop + r * SndGap;
        if (p.y < y - 3.f || p.y > y + 38.f) continue;
        row = r;
        part = -1;
        if (r == rows - 1) return std::fabs(p.x - 640.f) < 200.f;    // BACK
        if (p.x >= 690.f && p.x <= 740.f) part = 0;
        else if (p.x > 740.f && p.x < 930.f) part = 1;
        else if (p.x >= 930.f && p.x <= 980.f) part = 2;
        return p.x > 250.f && p.x < 1030.f;
    }
    return false;
}

void Game::handleSoundsMouse(const sf::Event& event) {
    const int volumeRow = Sounds::SfxCount;
    int row = 0, part = -1;
    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        if (soundsHit(window.mapPixelToCoords(move->position, hud), row, part)) sndRow = row;
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button != sf::Mouse::Button::Left) return;
        if (!soundsHit(window.mapPixelToCoords(click->position, hud), row, part)) return;
        sndRow = row;
        if (row == volumeRow + 1) { sounds.play(Sfx::Select); showSettings(); return; }
        if (part < 0) return;
        const int dir = part == 0 ? -1 : part == 2 ? 1 : 0;
        if (row < volumeRow) {
            if (dir != 0) sounds.changeVariant(static_cast<Sfx>(row), dir);
            else sounds.play(static_cast<Sfx>(row));
        } else if (dir != 0) sounds.changeVolume(dir);
    }
}

void Game::drawSounds() {
    text("SOUNDS", 46, {640.f, 22.f}, sf::Color(235, 248, 255), true);
    const int rows = Sounds::SfxCount + 2, volumeRow = Sounds::SfxCount;
    for (int r = 0; r < rows; ++r) {
        const float y = SndTop + r * SndGap;
        const bool on = r == sndRow;
        const sf::Color col = on ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240);
        if (r == rows - 1) { text(on ? "~  BACK  ~" : "BACK", 26, {640.f, y}, col, true); continue; }
        text(r == volumeRow ? "Volume" : Sounds::label(static_cast<Sfx>(r)), 24, {300.f, y}, col);
        const std::string name = r == volumeRow ? std::to_string(sounds.volume()) + " / 10"
                                                : Loc::tr("Sound") + " " + std::to_string(sounds.variant(static_cast<Sfx>(r)) + 1);
        sf::RectangleShape box({290.f, 36.f});
        box.setPosition({690.f, y - 1.f});
        box.setFillColor(on ? sf::Color(60, 90, 130, 230) : sf::Color(10, 25, 50, 170));
        box.setOutlineThickness(on ? 3.f : 1.f);
        box.setOutlineColor(on ? sf::Color(255, 232, 160) : sf::Color(100, 140, 180));
        window.draw(box);
        text("<", 26, {715.f, y - 1.f}, sf::Color::White, true);
        text(name, 22, {835.f, y + 3.f}, sf::Color::White, true);
        text(">", 26, {955.f, y - 1.f}, sf::Color::White, true);
    }
    text("Click < > or Left/Right to change (it plays)    Click the name / Enter: listen again    Esc: back", 16,
         {640.f, 694.f}, sf::Color(150, 185, 215), true);
}

void Game::drawControls() {
    text("CONTROLS", 52, {640.f, 50.f}, sf::Color(235, 248, 255), true);
    const int rows = Controls::ActionCount + 2;
    for (int r = 0; r < rows; ++r) {
        const float y = 150.f + r * 62.f;
        const bool on = r == ctlRow;
        if (r < Controls::ActionCount) {
            const Action a = static_cast<Action>(r);
            text(Controls::label(a), 28, {330.f, y}, on ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240));
            for (int s = 0; s < Controls::Slots; ++s) {
                const bool cell = on && s == ctlSlot;
                sf::RectangleShape box({170.f, 46.f});
                box.setPosition({690.f + s * 200.f, y - 4.f});
                box.setFillColor(cell ? sf::Color(60, 90, 130, 230) : sf::Color(10, 25, 50, 170));
                box.setOutlineThickness(cell ? 3.f : 1.f);
                box.setOutlineColor(cell ? sf::Color(255, 232, 160) : sf::Color(100, 140, 180));
                window.draw(box);
                const std::string label = (cell && listening) ? "press a key..." : Controls::keyName(controls.get(a, s));
                text(label, 22, {775.f + s * 200.f, y + 5.f}, sf::Color::White, true);
            }
        } else {
            const std::string label = r == Controls::ActionCount ? "RESET TO DEFAULTS" : "BACK";
            text(on ? "~  " + label + "  ~" : label, 28, {640.f, y}, on ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240), true);
        }
    }
    text(listening ? "Press the new key   (Esc = cancel)"
                   : "Mouse or arrows to choose    Click / Enter: change    Right-click / Delete: clear    Esc: back",
         18, {640.f, 680.f}, sf::Color(150, 185, 215), true);
}

// ---- Main menu > CHARACTER: pick who you play before starting a level ----
namespace {
const char* const CharacterNames[Player::Count_] = {"Aymen", "Ihab", "Achraf"};
constexpr float CardW = 300.f, CardH = 380.f, CardTop = 130.f;
float cardCentre(int k) { return 640.f + (k - 1) * 340.f; }
}

void Game::showCharacters() {
    screen = Screen::Character;
    charCursor = character;
    for (int i = 0; i < Player::Count_; ++i) {
        previews[i] = std::make_unique<Player>(assets, i);
        previewHeroes[i] = Hero{};
        previewHeroes[i].onGround = true;
    }
    fade = 0.6f;
}

void Game::saveCharacter() const {
    saveSettings();
}

void Game::selectCharacter(int index) {
    character = charCursor = (index + Player::Count_) % Player::Count_;
    player = std::make_unique<Player>(assets, character);
    saveCharacter();
    sounds.play(Sfx::Select);
}

bool Game::characterHit(sf::Vector2f p, int& card) const {
    for (int k = 0; k < Player::Count_; ++k)
        if (std::fabs(p.x - cardCentre(k)) < CardW / 2 && p.y > CardTop && p.y < CardTop + CardH) { card = k; return true; }
    if (std::fabs(p.x - 640.f) < 160.f && p.y > 590.f && p.y < 640.f) { card = Player::Count_; return true; }
    return false;
}

void Game::handleCharacterKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard::Key;
    if (key == K::Escape || key == K::Enter) { sounds.play(Sfx::Select); showMainMenu(); menu.select(1); return; }
    if (key == K::Left || key == K::A) { sounds.play(Sfx::Hover); selectCharacter(character - 1); }
    if (key == K::Right || key == K::D) { sounds.play(Sfx::Hover); selectCharacter(character + 1); }
}

void Game::handleCharacterMouse(const sf::Event& event) {
    int card = 0;
    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        charCursor = characterHit(window.mapPixelToCoords(move->position, hud), card) ? card : -1;
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button != sf::Mouse::Button::Left) return;
        if (!characterHit(window.mapPixelToCoords(click->position, hud), card)) return;
        if (card == Player::Count_) { sounds.play(Sfx::Select); showMainMenu(); menu.select(1); }
        else selectCharacter(card);
    }
}

void Game::drawCharacters() {
    text("CHOOSE YOUR CHARACTER", 46, {640.f, 50.f}, sf::Color(235, 248, 255), true);
    for (int k = 0; k < Player::Count_; ++k) {
        const bool chosen = k == character, hover = k == charCursor;
        sf::RectangleShape card({CardW, CardH});
        card.setPosition({cardCentre(k) - CardW / 2, CardTop});
        card.setFillColor(chosen ? sf::Color(60, 90, 130, 215) : sf::Color(10, 25, 50, hover ? 200 : 150));
        card.setOutlineThickness(chosen ? 4.f : 1.5f);
        card.setOutlineColor(chosen ? sf::Color(255, 232, 160) : hover ? sf::Color(170, 205, 235) : sf::Color(100, 140, 180));
        window.draw(card);
        // a soft light under the feet
        sf::RectangleShape floor({210.f, 6.f});
        floor.setOrigin({105.f, 3.f});
        floor.setPosition({cardCentre(k), 430.f});
        floor.setFillColor(sf::Color(150, 205, 245, chosen ? 120 : 60));
        window.draw(floor);
        Hero h = previewHeroes[k];
        h.x = cardCentre(k);
        h.y = 430.f;
        h.facingRight = true;
        if (previews[k]) previews[k]->draw(window, h, 1.5f);   // always the first (standing) frame: characters only move inside the game
        text(CharacterNames[k], 26, {cardCentre(k), 448.f}, chosen ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240), true);
        text(chosen ? "SELECTED" : "Click to choose", 17, {cardCentre(k), 484.f},
             chosen ? sf::Color(150, 255, 170) : sf::Color(150, 185, 215), true);
    }
    const bool backOn = charCursor == Player::Count_;
    text(backOn ? "~  BACK  ~" : "BACK", 30, {640.f, 596.f}, backOn ? sf::Color(255, 232, 160) : sf::Color(180, 215, 240), true);
    text("Left/Right or click: choose    Enter / Esc: back", 17, {640.f, 690.f}, sf::Color(150, 185, 215), true);
}

void Game::handleEvents() {
    while (const std::optional<sf::Event> event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) { window.close(); return; }

        if (screen == Screen::Controls) {
            if (const auto* k = event->getIf<sf::Event::KeyPressed>()) handleControlsKey(k->code);
            handleControlsMouse(*event);
            continue;
        }

        if (screen == Screen::Question) {
            if (const auto* k = event->getIf<sf::Event::KeyPressed>()) handleQuestionKey(k->code);
            if (screen == Screen::Question) handleQuestionMouse(*event);
            continue;
        }

        if (screen == Screen::Character) {
            if (const auto* k = event->getIf<sf::Event::KeyPressed>()) handleCharacterKey(k->code);
            if (screen == Screen::Character) handleCharacterMouse(*event);
            continue;
        }

        if (screen == Screen::Graphics) {
            if (const auto* k = event->getIf<sf::Event::KeyPressed>()) handleGraphicsKey(k->code);
            handleGraphicsMouse(*event);
            continue;
        }

        if (screen == Screen::SoundSettings) {
            if (const auto* k = event->getIf<sf::Event::KeyPressed>()) handleSoundsKey(k->code);
            handleSoundsMouse(*event);
            continue;
        }

        if (screen == Screen::MainMenu || screen == Screen::Settings || screen == Screen::Language || screen == Screen::StageSelect) {
            const int before = menu.selection();
            const auto chosen = menu.handle(*event, window, hud);
            if (menu.selection() != before) sounds.play(Sfx::Hover);
            if (chosen) { sounds.play(Sfx::Select); choose(*chosen); }
            if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                if (k->code == Kb::Escape && screen == Screen::Settings) leaveSettings();
                if (k->code == Kb::Escape && screen == Screen::Language) showSettings();
                if (k->code == Kb::Escape && screen == Screen::StageSelect) showMainMenu();
            }
            continue;
        }

        const auto* k = event->getIf<sf::Event::KeyPressed>();
        if (event->is<sf::Event::FocusLost>() && screen == Screen::Playing) pauseGame();

        // mouse: the MENU button while playing, and the pause / stage-complete menu
        if (screen == Screen::Playing) {
            if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>())
                if (click->button == sf::Mouse::Button::Left &&
                    menuButton().contains(window.mapPixelToCoords(click->position, hud)))
                { sounds.play(Sfx::Select); pauseGame(); }
        } else if (screen == Screen::Paused || screen == Screen::Complete) {
            if (k && k->code == Kb::Enter) {   // keyboard shortcut: Enter picks the highlighted item (main menu while paused)
                sounds.play(Sfx::Select);
                if (screen == Screen::Complete) pauseChoice(pauseMenu.selection()); else showMainMenu();
                continue;
            }
            const int before = pauseMenu.selection();
            const auto chosen = pauseMenu.handle(*event, window, hud);
            if (pauseMenu.selection() != before) sounds.play(Sfx::Hover);
            if (chosen) { sounds.play(Sfx::Select); pauseChoice(*chosen); continue; }
        }
        if (!k) continue;

        if (screen == Screen::Playing) {
            if (controls.matches(Action::Jump, k->code)) input.jumpPressed = true;
            if (k->code == Kb::Escape) pauseGame();
            if (controls.matches(Action::Restart, k->code)) startStage(stage);
        } else if (screen == Screen::Paused) {
            if (k->code == Kb::Escape) screen = Screen::Playing;
            if (k->code == Kb::Enter) showMainMenu();
        } else if (screen == Screen::Complete) {
            if (k->code == Kb::Enter) showMainMenu();
        }
    }
}

void Game::updateCamera(float dt, bool snap) {
    const float lead = world.hero.facingRight ? 110.f : -110.f;
    const float target = std::clamp(world.hero.x + lead, 640.f, std::max(640.f, world.width - 640.f));
    const float x = camera.getCenter().x;
    const float k = snap ? 1.f : 1.f - std::exp(-4.f * dt);   // smooth follow
    camera.setCenter({x + (target - x) * k, 360.f});
}

void Game::update(float dt) {
    time += dt;
    fade = std::max(0.f, fade - dt * 2.f);
    flash = std::max(0.f, flash - dt * 3.f);
    if (screen == Screen::Paused) return;
    particles.update(dt);
    if (screen != Screen::Playing) return;

    input.left = controls.down(Action::Left);
    input.right = controls.down(Action::Right);
    input.run = controls.down(Action::Run);
    input.jumpHeld = controls.down(Action::Jump);

    // fixed time step: physics behaves the same on every computer
    accumulator += dt;
    while (accumulator >= World::Step) {
        const bool wasDead = world.hero.dead;
        world.update(input);
        accumulator -= World::Step;
        input.jumpPressed = false;

        const sf::Vector2f feet(world.hero.x, world.hero.y);
        const sf::Vector2f body = feet - sf::Vector2f(0.f, 26.f);
        if (world.evJump) sounds.play(Sfx::Jump);
        if (world.evLand) sounds.play(Sfx::Land);
        if (world.evKey) sounds.play(Sfx::Key);
        if (world.evDoor) sounds.play(Sfx::Door);
        if (world.evCheckpoint) sounds.play(Sfx::Checkpoint);
        if (!wasDead && world.hero.dead) sounds.play(Sfx::Death);
        if (world.evJump) particles.burst(feet, sf::Color(160, 220, 255), 10, 90);
        if (world.evLand) particles.burst(feet, sf::Color(170, 200, 220), 14, 110);
        if (world.evKey) particles.burst(body, sf::Color(255, 215, 110), 40, 220);
        if (world.evDoor) particles.burst(body, sf::Color(255, 190, 120), 50, 260);
        if (!wasDead && world.hero.dead) particles.burst(body, sf::Color(140, 230, 255), 60, 280);
        if (world.completed) {   // the hero reached the portal: the gate asks an OOP question first
            world.completed = false;
            world.exitLocked = true;
            openQuestion();
            break;
        }
    }
    // footsteps: one sound per stride while walking or running on the ground
    if (world.hero.onGround && !world.hero.dead && std::fabs(world.hero.vx) > 40.f) {
        stepTimer -= dt;
        if (stepTimer <= 0) { sounds.play(Sfx::Step); stepTimer = std::fabs(world.hero.vx) > 230.f ? 0.2f : 0.3f; }
    } else stepTimer = 0;
    player->update(world.hero, dt);
    updateCamera(dt, false);
}

void Game::text(const std::string& str, unsigned size, sf::Vector2f pos, sf::Color color, bool centre) {
    sf::Text t(assets.font, Loc::ui(Loc::tr(str)), size);
    if (centre) {
        const sf::FloatRect b = t.getLocalBounds();
        t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y});
    }
    t.setPosition(pos);
    t.setFillColor(color);
    t.setOutlineColor(sf::Color(5, 10, 25, 220));
    t.setOutlineThickness(2.f);
    window.draw(t);
}

// Text centred on a button; shrinks when the (translated) word is wider than the button's free space.
void Game::buttonText(const std::string& str, unsigned size, sf::Vector2f centre, float maxWidth, sf::Color color) {
    sf::Text t(assets.font, Loc::ui(Loc::tr(str)), size);
    sf::FloatRect b = t.getLocalBounds();
    if (b.size.x > maxWidth) {
        t.setScale({maxWidth / b.size.x, maxWidth / b.size.x});
    }
    t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    t.setPosition(centre);
    t.setFillColor(color);
    t.setOutlineColor(sf::Color(4, 10, 40, 230));
    t.setOutlineThickness(2.5f);
    window.draw(t);
}

// Light that follows the shape of a button (pointed ends) when it is selected.
void Game::buttonGlow(const sf::FloatRect& r, sf::Color color) {
    const float x = r.position.x, y = r.position.y, w = r.size.x, h = r.size.y, cy = y + h / 2.f;
    sf::ConvexShape shape(10);
    const sf::Vector2f pts[10] = {{x, cy}, {x + 0.045f * w, y + 0.14f * h}, {x + 0.075f * w, y}, {x + 0.925f * w, y}, {x + 0.955f * w, y + 0.14f * h},
                                  {x + w, cy}, {x + 0.955f * w, y + 0.86f * h}, {x + 0.925f * w, y + h}, {x + 0.075f * w, y + h}, {x + 0.045f * w, y + 0.86f * h}};
    for (std::size_t i = 0; i < 10; ++i) shape.setPoint(i, pts[i]);
    const float pulse = 0.5f + 0.5f * std::sin(time * 4.f);
    color.a = static_cast<std::uint8_t>(40 + 35 * pulse);
    shape.setFillColor(color);
    color.a = static_cast<std::uint8_t>(150 + 90 * pulse);
    shape.setOutlineColor(color);
    shape.setOutlineThickness(3.f);
    window.draw(shape, sf::BlendAdd);
}

void Game::drawMainMenu() {
    static const char* const labels[4] = {"Play", "Characters", "Settings", "Exit"};
    for (int i = 0; i < 4; ++i) {
        const bool on = menu.selection() == i;
        if (on) buttonGlow(MenuButtons[i], ButtonColors[i]);
        const sf::FloatRect& r = MenuButtons[i];
        buttonText(labels[i], on ? 42u : 40u, {LabelX, r.position.y + r.size.y / 2.f + 2.f}, 178.f,
                   on ? sf::Color(255, 244, 200) : sf::Color(238, 246, 255));
    }
}

void Game::render() {
    // keep a 16:9 picture whatever the window size is
    const sf::Vector2f size(window.getSize());
    if (size.x <= 0 || size.y <= 0) return;
    const float scale = std::min(size.x / 1280.f, size.y / 720.f);
    const sf::Vector2f part(1280.f * scale / size.x, 720.f * scale / size.y);
    const sf::FloatRect port({(1.f - part.x) / 2.f, (1.f - part.y) / 2.f}, part);
    camera.setViewport(port);
    hud.setViewport(port);
    window.clear();

    const bool arch = screen == Screen::MainMenu;   // the picture menus
    const bool inMenu = screen == Screen::MainMenu || screen == Screen::Settings || screen == Screen::Controls ||
                        screen == Screen::SoundSettings || screen == Screen::Graphics || screen == Screen::Language || screen == Screen::Character || screen == Screen::StageSelect;
    const std::string theme = inMenu ? "blue" : world.theme;
    const float camX = inMenu ? 640.f + time * 30.f : camera.getCenter().x;
    sf::View view = camera;
    view.setCenter({camX, 360.f});
    window.setView(view);

    if (arch) {
        window.setView(hud);
        window.draw(sf::Sprite(assets.texture("menu_bg")));
        window.setView(view);
    } else level.drawBackground(window, theme, camX, time, !inMenu);
    if (!inMenu) {
        level.drawObjects(window, world, time);
        player->draw(window, world.hero);
    }
    if (showParticles) {
        if (inMenu) view.setCenter({640.f, 360.f});
        window.setView(view);
        particles.draw(window, assets.texture("glow"), theme == "blue" ? sf::Color(150, 230, 255) : sf::Color(230, 170, 255));
        view.setCenter({camX, 360.f});
        window.setView(view);
    }
    if (!arch) level.drawForeground(window, theme, camX, !inMenu);

    window.setView(hud);
    sf::RectangleShape veil({1280.f, 720.f});
    if (inMenu) {
        if (!arch) {
            veil.setFillColor(sf::Color(3, 8, 20, 90));
            window.draw(veil);
        }
        if (screen == Screen::MainMenu) drawMainMenu();
        else if (screen == Screen::Controls) drawControls();
        else if (screen == Screen::SoundSettings) drawSounds();
        else if (screen == Screen::Graphics) drawGraphics();
        else if (screen == Screen::Character) drawCharacters();
        else {
            menu.draw(window, assets.font, screen == Screen::Settings ? "SETTINGS" : screen == Screen::Language ? "LANGUAGE"
                                      : screen == Screen::StageSelect ? "SELECT STAGE" : "BELOW THE LIGHT", time);
            text("Arrows / mouse to choose, Enter to confirm", 18, {640.f, 695.f}, sf::Color(150, 185, 215), true);
        }
    } else {
        if (flash > 0) { veil.setFillColor(sf::Color(190, 140, 255, alpha(flash))); window.draw(veil); }
        text(Loc::tr("Keys") + "  " + std::to_string(world.keysTaken()) + "/" + std::to_string(world.keys.size()), 24, {24.f, 18.f},
             sf::Color(255, 228, 150));
        text(Loc::tr("Falls") + "  " + std::to_string(world.deaths), 20, {24.f, 52.f}, sf::Color(190, 215, 240));
        text(Loc::tr("STAGE") + "  " + std::to_string(stage + 1) + "/" + std::to_string(StageCount), 20, {24.f, 80.f}, sf::Color(190, 215, 240));
        if (world.hero.x < 560)
            text(Loc::tr("Move") + ": " + Controls::keyName(controls.get(Action::Left, 0)) + "/" + Controls::keyName(controls.get(Action::Right, 0)) +
                 "   " + Loc::tr("Run") + ": " + Controls::keyName(controls.get(Action::Run, 0)) + "   " + Loc::tr("Jump") + ": " + Controls::keyName(controls.get(Action::Jump, 0)),
                 20, {640.f, 90.f}, sf::Color::White, true);
        if (screen == Screen::Playing) {
            const sf::FloatRect r = menuButton();
            const bool over = r.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window), hud));
            sf::RectangleShape box(r.size);
            box.setPosition(r.position);
            box.setFillColor(over ? sf::Color(60, 90, 130, 220) : sf::Color(10, 25, 50, 150));
            box.setOutlineThickness(2.f);
            box.setOutlineColor(over ? sf::Color(255, 232, 160) : sf::Color(100, 140, 180));
            window.draw(box);
            text("MENU", 22, {r.position.x + r.size.x / 2.f, r.position.y + 6.f}, sf::Color::White, true);
        }
        if (screen == Screen::Question) drawQuestion();
        if (screen == Screen::Paused || screen == Screen::Complete) {
            veil.setFillColor(sf::Color(3, 8, 20, 170));
            window.draw(veil);
            const bool done = screen == Screen::Complete;
            pauseMenu.draw(window, assets.font, done ? (stage + 1 >= StageCount ? "GAME COMPLETE" : "STAGE COMPLETE") : "PAUSED", time);
            text(done ? "Click or press Enter to choose" : "Click an option    Esc: continue    Enter: main menu", 18,
                 {640.f, 665.f}, sf::Color(150, 185, 215), true);
        }
    }
    if (showFps) {   // small counter in the bottom-left corner, visible on every screen
        const sf::Color col = shownFps >= 55.f ? sf::Color(150, 255, 170) : shownFps >= 30.f ? sf::Color(255, 232, 160) : sf::Color(255, 140, 140);
        text("FPS: " + std::to_string(static_cast<int>(shownFps + 0.5f)), 18, {14.f, 688.f}, col);
    }
    if (fade > 0) { veil.setFillColor(sf::Color(0, 0, 0, alpha(fade))); window.draw(veil); }
    window.display();
}

void Game::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        const float rawDt = clock.restart().asSeconds();
        const float dt = std::min(rawDt, 0.25f);   // large enough that 10-20 FPS does not slow the game down
        ++fpsFrames;                       // FPS = frames counted over half a second
        fpsTimer += rawDt;
        if (fpsTimer >= 0.5f) { shownFps = static_cast<float>(fpsFrames) / fpsTimer; fpsFrames = 0; fpsTimer = 0; }
        handleEvents();
        if (!window.isOpen()) break;
        update(dt);
        render();
    }
}
