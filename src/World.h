#pragma once
// Game rules and physics only. No SFML here, so it can be tested without a window.
#include <string>
#include <vector>

struct Box {
    float x = 0, y = 0, w = 0, h = 0;
    bool overlaps(const Box& o) const { return x < o.x + o.w && o.x < x + w && y < o.y + o.h && o.y < y + h; }
};

enum class PlatformType { Solid, Crumble, Moving };

struct Platform {
    PlatformType type = PlatformType::Solid;
    Box box;                      // current position
    float baseX = 0, baseY = 0;
    float moveX = 0, moveY = 0, period = 1;
    float crumbleTimer = -1;      // >= 0 : player stepped on it
    float goneTimer = 0;          // > 0  : collapsed, waiting to reappear
};

struct Door { Box box; int keysNeeded = 1; bool open = false; };
struct Key { float x = 0, y = 0; bool taken = false; };
struct Checkpoint { float x = 0, y = 0; bool active = false; };

struct Input {
    bool left = false, right = false, run = false;
    bool jumpHeld = false, jumpPressed = false;
};

struct Hero {
    float x = 0, y = 0;           // x = centre, y = feet
    float vx = 0, vy = 0;
    bool onGround = false, facingRight = true, dead = false;
    float deadTimer = 0, landTimer = 0, coyote = 0, jumpBuffer = 0;
    int ground = -1;              // index of the platform we stand on
    Box box() const { return {x - HalfW, y - Height, HalfW * 2, Height}; }
    static constexpr float HalfW = 20.f, Height = 125.f;   // hitbox: a bit smaller than the drawn character (about 160 px tall, see SpriteScale in Player.cpp)
};

class World {
public:
    static constexpr float Step = 1.f / 120.f;

    bool load(const std::string& path);
    void update(const Input& in);          // advances exactly one Step

    bool exists(const Platform& p) const;  // solid right now?
    int keysTaken() const;

    float width = 1280, height = 720;
    std::string theme = "blue";

    Hero hero;
    std::vector<Platform> platforms;
    std::vector<Box> spikes;
    std::vector<Door> doors;
    std::vector<Key> keys;
    std::vector<Checkpoint> checkpoints;
    Box exit;
    bool exitLocked = false;   // after a wrong answer: the portal stays shut until the hero steps away from it

    float time = 0;
    int deaths = 0;
    bool completed = false;
    // one-step events, used for effects (and sounds later)
    bool evJump = false, evLand = false, evKey = false, evDoor = false, evCheckpoint = false;

private:
    void respawn();
    void movePlatforms();
    void moveHero(float dx, float dy);
    std::vector<Box> solids(std::vector<int>& ids) const;
    float spawnX = 0, spawnY = 0;
};
