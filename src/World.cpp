#include "World.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace {
    constexpr float WalkSpeed = 190.f, RunSpeed = 330.f;
    constexpr float GroundAccel = 2200.f, AirAccel = 1500.f;
    constexpr float Gravity = 1900.f, JumpSpeed = 720.f, MaxFall = 900.f;

}

bool World::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) return false;
    *this = World{};
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream s(line);
        std::string type;
        if (!(s >> type) || type[0] == '#') continue;
        if (type == "world") s >> width >> height;
        else if (type == "spawn") s >> spawnX >> spawnY;
        else if (type == "solid" || type == "crumble" || type == "move") {
            Platform p;
            s >> p.box.x >> p.box.y >> p.box.w >> p.box.h;
            p.baseX = p.box.x;
            p.baseY = p.box.y;
            if (type == "crumble") p.type = PlatformType::Crumble;
            if (type == "move") {
                p.type = PlatformType::Moving;
                s >> p.moveX >> p.moveY >> p.period;
            }
            platforms.push_back(p);
        }
        else if (type == "spikes") { Box b; s >> b.x >> b.y >> b.w >> b.h; spikes.push_back(b); }
        else if (type == "door") {
            Door d;
            s >> d.box.x >> d.box.y >> d.box.w >> d.box.h >> d.keysNeeded;
            doors.push_back(d);
        }
        else if (type == "key") { Key k; s >> k.x >> k.y; keys.push_back(k); }
        else if (type == "checkpoint") { Checkpoint c; s >> c.x >> c.y; checkpoints.push_back(c); }
        else if (type == "exit") {
            float x, y;
            s >> x >> y;                       // y = ground level under the portal
            exit = { x - 30, y - 110, 60, 110 };
        }
    }
    respawn();
    return !platforms.empty();
}

bool World::exists(const Platform& p) const {
    if (p.goneTimer > 0) return false;
    return true;
}

int World::keysTaken() const {
    return static_cast<int>(std::count_if(keys.begin(), keys.end(), [](const Key& k) { return k.taken; }));
}

void World::respawn() {
    hero = Hero{};
    hero.x = spawnX;
    hero.y = spawnY;
    time = 0;
    for (auto& p : platforms) {
        p.crumbleTimer = -1;
        p.goneTimer = 0;
        p.box.x = p.baseX;
        p.box.y = p.baseY;
    }
}

std::vector<Box> World::solids(std::vector<int>& ids) const {
    std::vector<Box> out;
    ids.clear();
    for (std::size_t i = 0; i < platforms.size(); ++i)
        if (exists(platforms[i])) { out.push_back(platforms[i].box); ids.push_back(static_cast<int>(i)); }
    for (const auto& d : doors)
        if (!d.open) { out.push_back(d.box); ids.push_back(-1); }
    return out;
}

void World::movePlatforms() {
    for (std::size_t i = 0; i < platforms.size(); ++i) {
        Platform& p = platforms[i];
        if (p.type == PlatformType::Moving) {
            const float k = 0.5f - 0.5f * std::cos(6.2831853f * time / p.period);
            const float nx = p.baseX + p.moveX * k, ny = p.baseY + p.moveY * k;
            const float dx = nx - p.box.x, dy = ny - p.box.y;
            p.box.x = nx;
            p.box.y = ny;
            if (hero.ground == static_cast<int>(i) && exists(p)) {   // carry the hero
                hero.x += dx;
                hero.y += dy;
            }
        }
        if (p.type == PlatformType::Crumble) {
            if (p.goneTimer > 0) {
                p.goneTimer -= Step;
                if (p.goneTimer <= 0 && p.box.overlaps(hero.box())) p.goneTimer = Step;
            }
            else if (p.crumbleTimer >= 0) {
                p.crumbleTimer += Step;
                if (p.crumbleTimer > 0.55f) { p.crumbleTimer = -1; p.goneTimer = 3.f; }
            }
        }
    }
}

void World::moveHero(float dx, float dy) {
    std::vector<int> ids;
    const std::vector<Box> walls = solids(ids);

    hero.x += dx;
    for (const Box& w : walls) {
        const Box h = hero.box();
        if (!h.overlaps(w)) continue;
        if (dx > 0) hero.x = w.x - h.w / 2;
        else if (dx < 0) hero.x = w.x + w.w + h.w / 2;
        else continue;
        hero.vx = 0;
    }

    hero.y += dy;
    hero.onGround = false;
    hero.ground = -1;
    for (std::size_t i = 0; i < walls.size(); ++i) {
        const Box& w = walls[i];
        const Box h = hero.box();
        if (!h.overlaps(w)) continue;
        if (dy >= 0) {
            hero.y = w.y;
            hero.onGround = true;
            hero.ground = ids[i];
        }
        else {
            hero.y = w.y + w.h + h.h;
        }
        hero.vy = 0;
    }
}

void World::update(const Input& in) {
    evJump = evLand = evKey = evDoor = evCheckpoint = false;
    if (completed) return;

    if (hero.dead) {
        hero.deadTimer += Step;
        if (hero.deadTimer > 1.0f) respawn();
        return;
    }

    time += Step;
    movePlatforms();

    // horizontal speed
    const float dir = (in.right ? 1.f : 0.f) - (in.left ? 1.f : 0.f);
    const float target = dir * (in.run ? RunSpeed : WalkSpeed);
    const float accel = (hero.onGround ? GroundAccel : AirAccel) * Step;
    hero.vx += std::clamp(target - hero.vx, -accel, accel);
    if (dir != 0) hero.facingRight = dir > 0;

    // jump, with "coyote time" and a small input buffer so it feels fair
    hero.coyote = hero.onGround ? 0.09f : hero.coyote - Step;
    hero.jumpBuffer = in.jumpPressed ? 0.10f : hero.jumpBuffer - Step;
    if (hero.jumpBuffer > 0 && hero.coyote > 0) {
        hero.vy = -JumpSpeed;
        hero.coyote = hero.jumpBuffer = 0;
        evJump = true;
    }
    if (!in.jumpHeld && hero.vy < -260.f) hero.vy = -260.f;   // short hop
    hero.vy = std::min(hero.vy + Gravity * Step, MaxFall);

    const bool wasAirborne = !hero.onGround;
    const float fallSpeed = hero.vy;
    moveHero(hero.vx * Step, hero.vy * Step);
    hero.x = std::clamp(hero.x, Hero::HalfW, width - Hero::HalfW);

    hero.landTimer = std::max(0.f, hero.landTimer - Step);
    if (wasAirborne && hero.onGround && fallSpeed > 250.f) { hero.landTimer = 0.2f; evLand = true; }

    if (hero.onGround && hero.ground >= 0) {
        Platform& p = platforms[hero.ground];
        if (p.type == PlatformType::Crumble && p.crumbleTimer < 0) p.crumbleTimer = 0;
    }

    const Box h = hero.box();
    for (auto& k : keys)
        if (!k.taken && h.overlaps({ k.x - 18, k.y - 22, 36, 44 })) { k.taken = true; evKey = true; }

    for (auto& d : doors) {
        const Box reach{ d.box.x - 30, d.box.y, d.box.w + 60, d.box.h };
        if (!d.open && keysTaken() >= d.keysNeeded && h.overlaps(reach)) { d.open = true; evDoor = true; }
    }

    for (auto& c : checkpoints)
        if (!c.active && hero.onGround && std::fabs(hero.x - c.x) < 40 && std::fabs(hero.y - c.y) < 10) {
            c.active = true;
            evCheckpoint = true;
            spawnX = c.x;
            spawnY = c.y;
        }

    bool hit = hero.y > height + 60;
    for (const Box& s : spikes)
        if (h.overlaps({ s.x + 4, s.y + 8, s.w - 8, s.h - 8 })) hit = true;
    if (hit) { hero.dead = true; hero.deadTimer = 0; ++deaths; }

    if (!h.overlaps(exit)) exitLocked = false;
    else if (!exitLocked && keysTaken() >= static_cast<int>(keys.size())) completed = true;   // the portal opens only with every key
}
