// Headless check that a level can really be finished: searches over player inputs.
//   g++ -std=c++17 -O2 -Isrc src/World.cpp tests/solve.cpp -o solve
//   ./solve assets/levels/explore1.txt 0
#include "World.h"
#include <cmath>
#include <cstdio>
#include <queue>
#include <string>
#include <unordered_set>

struct Node { World w; bool jumpHeld; int steps; float score; };
struct Less { bool operator()(const Node* a, const Node* b) const { return a->score < b->score; } };

static std::string keyOf(const World& w, bool j) {
    const Hero& h = w.hero;
    std::string k;
    auto add = [&](int v) { k += std::to_string(v); k += ','; };
    add(int(h.x / 12)); add(int(h.y / 12)); add(int(h.vx / 90)); add(int(h.vy / 150));
    add(h.onGround); add(j); add(w.keysTaken());
    for (const auto& d : w.doors) add(d.open);
    for (const auto& p : w.platforms) {
        if (p.type == PlatformType::Moving && std::fabs(p.baseX - h.x) < 450) add(int(std::fmod(w.time, p.period) * 3));
        if (p.type == PlatformType::Crumble) add(p.goneTimer > 0);
    }
    return k;
}

int main(int argc, char** argv) {
    World start;
    if (argc < 2 || !start.load(argv[1])) { std::puts("cannot load level"); return 2; }
    std::priority_queue<Node*, std::vector<Node*>, Less> open;
    std::unordered_set<std::string> seen;
    open.push(new Node{start, false, 0, 0});
    float best = 0; int bestKeys = 0; float topAt[4] = {0,0,0,0};
    for (int visited = 0; !open.empty() && visited < 600000; ++visited) {
        Node* n = open.top(); open.pop();
        if (n->w.hero.x > best) best = n->w.hero.x;
        { int k = n->w.keysTaken(); if (k > bestKeys) bestKeys = k; if (n->w.hero.x > topAt[k]) topAt[k] = n->w.hero.x; }
        for (int dir = -1; dir <= 1; ++dir)
        for (int run = 0; run < 2; ++run)
        for (int jump = 0; jump < 2; ++jump)
        {
            if (dir == 0 && run) continue;
            Node* c = new Node{n->w, jump == 1, n->steps + 1, 0};
            Input in;
            in.left = dir < 0; in.right = dir > 0; in.run = run; in.jumpHeld = jump;
            bool dead = false;
            for (int s = 0; s < 12 && !dead; ++s) {          // one decision every 0.1 s
                in.jumpPressed = s == 0 && jump && !n->jumpHeld;
                c->w.update(in);
                dead = c->w.hero.dead;
            }
            if (c->w.completed) {
                std::printf("SOLVABLE %s  (about %.0f s of perfect play, %d keys)\n", argv[1], c->steps * 0.1, c->w.keysTaken());
                return 0;
            }
            if (dead || !seen.insert(keyOf(c->w, c->jumpHeld)).second) { delete c; continue; }
            // aim at the next missing key (in file order), then at the exit
            float tx = c->w.exit.x, ty = c->w.exit.y + c->w.exit.h;
            for (const auto& k : c->w.keys) if (!k.taken) { tx = k.x; ty = k.y; break; }
            c->score = c->w.keysTaken() * 100000.f - std::fabs(tx - c->w.hero.x) - 2.f * std::fabs(ty - c->w.hero.y) - c->steps * 2.f;
            for (const auto& d : c->w.doors) if (d.open) c->score += 20000;
            open.push(c);
        }
        delete n;
    }
    std::printf("NOT SOLVED %s  furthest x = %.0f  keys = %d  (reach by keys: %.0f %.0f %.0f %.0f)\n", argv[1], best, bestKeys, topAt[0], topAt[1], topAt[2], topAt[3]);
    return 1;
}
