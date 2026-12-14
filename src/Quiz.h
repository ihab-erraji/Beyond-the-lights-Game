#pragma once
// The OOP questions asked at the gate of every stage. No SFML here.
// Questions live in assets/questions.txt (English). assets/questions_fr.txt and assets/questions_ar.txt hold the same
// questions in French and Arabic, in the same order, so they can be edited or extended without rebuilding.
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
    bool load(const std::string& path);   // path of questions.txt; the _fr / _ar files next to it are loaded too (optional)
    bool empty() const { return all.empty(); }
    // A random question that was not asked yet, options shuffled. language: 0 English, 1 French, 2 Arabic.
    // Which question comes is the same in every language (and the history counts it once), only the wording changes.
    Question draw(int language = 0);

private:
    static std::uint64_t hashOf(const std::string& s);
    void refillBag();
    void saveHistory() const;
    std::vector<Question> all;            // English, the reference
    std::vector<Question> translated[2];  // French, Arabic: empty if the file is missing or does not match questions.txt
    static std::vector<Question> parse(const std::string& path);
    static bool sameShape(const std::vector<Question>& a, const std::vector<Question>& b);
    std::vector<int> bag;                 // questions not asked yet in this round
    std::set<std::uint64_t> used;         // questions already asked in this round (by text hash)
    std::string historyPath;
    std::uint64_t lastAsked = 0;
    std::mt19937 rng{ std::random_device{}() };
};
