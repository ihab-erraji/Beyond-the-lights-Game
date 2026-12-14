#pragma once
#include "Assets.h"
#include "Controls.h"
#include "Sounds.h"
#include "Ui.h"
#include "Level.h"
#include "Menu.h"
#include "Particles.h"
#include "Player.h"
#include "Quiz.h"
#include "World.h"
#include <array>
#include <filesystem>
#include <memory>

class Game {
public:
    explicit Game(const std::filesystem::path& assetsFolder);
    void run();

private:
    enum class Screen { MainMenu, Settings, Controls, SoundSettings, Graphics, Language, Character, StageSelect, Playing, Question, Paused, Complete, Message };
    enum class Msg { Intro, OutOfHearts, Win, Lose };

    void openWindow();
    void handleEvents();
    void update(float dt);
    void render();
    void showMainMenu();
    void drawMainMenu();
    void buttonText(const std::string& str, unsigned size, sf::Vector2f centre, float maxWidth, sf::Color color);
    void buttonGlow(const sf::FloatRect& r, sf::Color color);
    void showSettings();
    void showGraphics();
    void showLanguage();
    void showCharacters();
    void saveCharacter() const;
    void handleCharacterKey(sf::Keyboard::Key key);
    void handleCharacterMouse(const sf::Event& event);
    void drawCharacters();
    bool characterHit(sf::Vector2f point, int& card) const;   // card 0..2, or 3 = BACK button
    void selectCharacter(int index);
    std::string particlesLabel() const;
    void applyGraphics();
    void saveGraphics() const;
    void saveSettings() const;
    void loadSettings();
    void stepFps(int dir);
    void startFpsEdit();
    void commitFps();
    void applyFramerate();
    float graphicsRowY(int row) const;
    static sf::Vector2u desktopSize();
    static std::vector<sf::Vector2u> resolutionsFor(int ratio);
    static int closestResolution(const std::vector<sf::Vector2u>& list, unsigned width);
    std::string fpsLimitName() const;
    void handleGraphicsKey(sf::Keyboard::Key key);
    void handleGraphicsMouse(const sf::Event& event);
    void drawGraphics();
    bool graphicsHit(sf::Vector2f point, int& row, int& part) const;
    void changeGraphics(int row, int direction);
    std::string modeName(int mode) const;
    std::string resolutionName(int index) const;
    void leaveSettings();
    void showControls();
    void handleControlsKey(sf::Keyboard::Key key);
    void drawControls();
    void showSounds();
    void handleSoundsKey(sf::Keyboard::Key key);
    void handleSoundsMouse(const sf::Event& event);
    void drawSounds();
    bool soundsHit(sf::Vector2f point, int& row, int& part) const;
    void pauseGame();
    void pauseChoice(int item);
    bool controlsHit(sf::Vector2f point, int& row, int& slot) const;
    void handleControlsMouse(const sf::Event& event);
    void startStage(int stageIndex, bool intro = false);
    void openMessage(Msg kind);
    void confirmMessage();
    void drawMessage();
    void drawHearts();
    void showStages();
    void saveProgress() const;
    // Gate question: asked when the hero reaches the portal; a right answer finishes the stage
    void finishStage();
    void openQuestion();
    void answerQuestion(int option);
    void continueAfterQuestion();
    void handleQuestionKey(sf::Keyboard::Key key);
    void handleQuestionMouse(const sf::Event& event);
    void drawQuestion();
    std::vector<std::string> wrapLines(const std::string& str, unsigned size, float maxWidth) const;
    sf::FloatRect questionButton(int i) const;
    void choose(int item);
    void updateCamera(float dt, bool snap);
    void text(const std::string& str, unsigned size, sf::Vector2f pos, sf::Color color, bool centre = false, float maxWidth = 0.f);

    std::string winTitle = "BELOW THE LIGHT";
    sf::RenderWindow window;
    sf::View camera, hud;
    Assets assets;
    Level level;
    std::unique_ptr<Player> player;
    Particles particles;
    Menu menu, pauseMenu;
    World world;
    Input input;
    Controls controls;
    Sounds sounds;
    int sndRow = 0;
    int sndDrag = -1;                 // slider row being dragged with the mouse (-1 = none)
    bool settingsFromPause = false;   // true when Settings was opened from the in-game pause menu
    float stepTimer = 0;
    std::filesystem::path controlsFile;
    int ctlRow = 0, ctlSlot = 0;
    bool listening = false;
    Screen screen = Screen::MainMenu;
    bool showParticles = true;
    // Playable character (0..2), chosen in the main menu > CHARACTER and remembered in character.cfg
    int character = 0, charCursor = 0;
    // Stages: 5. unlocked = how many stages the player may start
    static constexpr int StageCount = 5;
    int stage = 0, unlocked = 1;
    static constexpr int MaxHearts = 3;        // falls allowed per stage: the 3rd fall restarts the stage
    static constexpr int FinalQuestions = 3;   // questions at the portal of the last stage
    int finalCorrect = 0;
    Msg msgKind = Msg::Intro;
    std::string msgTitle;
    std::vector<std::string> msgLines;
    Quiz quiz;
    Question question;
    std::vector<std::string> questionLines;
    int questionSel = 0, questionAnswer = -1;   // questionAnswer: -1 = not answered yet
    std::filesystem::path progressFile;
    std::filesystem::path characterFile;
    // Graphics: 0 = windowed, 1 = borderless fullscreen (desktop size), 2 = exclusive fullscreen
    int displayMode = 0, resIndex = 0, pendMode = 0, pendRes = 0, gfxRow = 0;
    int ratioIndex = 0, pendRatio = 0;   // 0 = 16:9, 1 = 4:3, 2 = 16:10
    std::vector<sf::Vector2u> resolutions;
    // FPS limit choices: -1 = VSync, 0 = unlimited, otherwise a frame-rate cap (applied at once, no APPLY needed)
    std::vector<int> fpsLimits;   // presets for the arrow keys; any other number can be typed
    int fpsValue = -1;            // -1 = VSync, 0 = unlimited, otherwise the cap (10..1000)
    bool fpsEditing = false;
    std::string fpsBuffer;
    bool showFps = false;
    float fpsTimer = 0, shownFps = 0, drawMs = 0, presentMs = 0;
    int fpsFrames = 0;
    std::filesystem::path graphicsFile, languageFile, settingsFile;
    float time = 0, accumulator = 0, fade = 1, flash = 0;
};
