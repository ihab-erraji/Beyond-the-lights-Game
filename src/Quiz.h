#pragma once
// The OOP questions asked at the gate of every stage. No SFML here.
// Questions live in assets/questions.txt, so they can be edited or extended without rebuilding.
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <vector>

struct Question {
    std::string text;                  // may contain several lines
    std::vector<std::string> options;  // shown in this order
    int correct = 0;                   // index into options
};

class Quiz {
public:
    // Remembers which questions were already asked, even after the game is closed, so a question
    // only comes back after ALL the others were asked. Call before load().
    void setHistoryFile(const std::string& path) { historyPath = path; }
    bool load(const std::string& path);   // false if the file is missing or has no valid question
    bool empty() const { return all.empty(); }
    Question draw();                      // a random question that was not asked yet, options shuffled

private:
    static std::uint64_t hashOf(const std::string& s);
    void refillBag();
    void saveHistory() const;
    std::vector<Question> all;
    std::vector<int> bag;                 // questions not asked yet in this round
    std::set<std::uint64_t> used;         // questions already asked in this round (by text hash)
    std::string historyPath;
    std::uint64_t lastAsked = 0;
    std::mt19937 rng{std::random_device{}()};
};
