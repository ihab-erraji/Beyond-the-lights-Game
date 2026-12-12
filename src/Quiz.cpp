#include "Quiz.h"
#include <algorithm>
#include <fstream>
#include <set>

namespace {
std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
std::string unescape(const std::string& s) {   // "\n" in the file means a line break
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == 'n') { out += '\n'; ++i; }
        else out += s[i];
    }
    return out;
}
}

// File format (blank line between questions, lines starting with # are comments):
//   Q: question text           (use \n for a new line)
//   A: a wrong answer
//   A*: the right answer       (exactly one per question; 2 to 5 answers)
bool Quiz::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    all.clear();
    bag.clear();
    Question q;
    int rightCount = 0;
    auto flush = [&] {
        if (!q.text.empty() && q.options.size() >= 2 && q.options.size() <= 5 && rightCount == 1) all.push_back(q);
        q = Question{};
        rightCount = 0;
    };
    std::string raw;
    while (std::getline(in, raw)) {
        const std::string line = trim(raw);
        if (line.empty()) { flush(); continue; }
        if (line[0] == '#') continue;
        if (line.rfind("Q:", 0) == 0) { flush(); q.text = unescape(trim(line.substr(2))); }
        else if (line.rfind("A*:", 0) == 0) { q.correct = static_cast<int>(q.options.size()); q.options.push_back(unescape(trim(line.substr(3)))); ++rightCount; }
        else if (line.rfind("A:", 0) == 0) q.options.push_back(unescape(trim(line.substr(2))));
    }
    flush();
    used.clear();
    if (!historyPath.empty()) {
        std::ifstream h(historyPath);
        std::uint64_t v = 0;
        while (h >> v) used.insert(v);
    }
    refillBag();
    return !all.empty();
}

std::uint64_t Quiz::hashOf(const std::string& s) {   // FNV-1a: the same value on every run
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; }
    return h;
}

// bag = every question not asked yet in this round; when none is left a new round starts
void Quiz::refillBag() {
    bag.clear();
    for (int i = 0; i < static_cast<int>(all.size()); ++i)
        if (!used.count(hashOf(all[i].text))) bag.push_back(i);
    if (bag.empty() && !all.empty()) {
        used.clear();
        for (int i = 0; i < static_cast<int>(all.size()); ++i)
            if (all.size() < 2 || hashOf(all[i].text) != lastAsked) bag.push_back(i);   // not the question just asked
    }
    std::shuffle(bag.begin(), bag.end(), rng);
}

void Quiz::saveHistory() const {
    if (historyPath.empty()) return;
    std::ofstream out(historyPath);
    for (std::uint64_t v : used) out << v << '\n';
}

Question Quiz::draw() {
    if (all.empty()) return {};
    if (bag.empty()) refillBag();
    Question q = all[bag.back()];
    bag.pop_back();
    lastAsked = hashOf(q.text);
    used.insert(lastAsked);
    saveHistory();
    const std::string right = q.options[q.correct];
    std::shuffle(q.options.begin(), q.options.end(), rng);
    q.correct = static_cast<int>(std::find(q.options.begin(), q.options.end(), right) - q.options.begin());
    return q;
}
