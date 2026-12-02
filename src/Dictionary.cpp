#include "Dictionary.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>

namespace {

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string trim(const std::string& s) {
    const std::size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    const std::size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

WordType parseType(const std::string& name) {
    if (name == "EASTER_EGG_KWITANG") return WordType::EasterEgg;
    if (name == "FLIP_COIN") return WordType::FlipCoin;
    if (name == "ROLL_DICE") return WordType::RollDice;
    if (name == "SPINNER") return WordType::Spinner;
    if (name == "STOPWATCH") return WordType::Stopwatch;
    if (name == "CALCULATOR") return WordType::Calculator;
    return WordType::Normal;
}

} // namespace

void Dictionary::addTo(Tree& target, const std::string& key, const std::string& meaning, WordType type) {
    bool inserted = false;
    Node* node = target.insert(toLower(key), Entry{meaning, type}, &inserted);
    if (inserted) return;

    // Key sama (misal "bulan" -> "month" dan "moon"): gabungkan artinya.
    if (node->value.meaning.find(meaning) == std::string::npos) {
        node->value.meaning += ", " + meaning;
    }
    if (type != WordType::Normal) node->value.type = type;
}

void Dictionary::add(const std::string& english, const std::string& indonesian, WordType type) {
    addTo(enToId, english, indonesian, type);
    addTo(idToEn, indonesian, english, type);
}

int Dictionary::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) return -1;

    std::string line;
    int loaded = 0;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const std::size_t p1 = line.find('|');
        if (p1 == std::string::npos) continue;
        const std::size_t p2 = line.find('|', p1 + 1);
        if (p2 == std::string::npos) continue;

        const std::string english = trim(line.substr(0, p1));
        const std::string indonesian = trim(line.substr(p1 + 1, p2 - p1 - 1));
        const std::string type = trim(line.substr(p2 + 1));
        if (english.empty() || indonesian.empty()) continue;

        add(english, indonesian, parseType(type));
        loaded++;
    }
    return loaded;
}

const Dictionary::Node* Dictionary::find(Direction dir, const std::string& word) const {
    return tree(dir).search(toLower(trim(word)));
}

bool Dictionary::remove(Direction dir, const std::string& word) {
    return tree(dir).remove(toLower(trim(word)));
}

std::vector<const Dictionary::Node*> Dictionary::list(Direction dir, const std::string& filter) const {
    const std::string query = toLower(trim(filter));
    std::vector<const Node*> result;
    tree(dir).inorder([&](const Node& node) {
        if (query.empty() || node.key.find(query) != std::string::npos) result.push_back(&node);
    });
    return result;
}
