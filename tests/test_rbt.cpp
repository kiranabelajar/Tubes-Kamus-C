#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "Dictionary.hpp"

int main() {
    // Insert dan delete acak: semua aturan RBT harus tetap terpenuhi.
    RedBlackTree<int> tree;
    std::mt19937 rng(42);
    std::vector<std::string> keys;
    for (int i = 0; i < 2000; i++) keys.push_back("k" + std::to_string(i * 7919 % 100003));

    for (const auto& k : keys) {
        tree.insert(k, 1);
        assert(tree.isValid());
    }
    const double bound = 2.0 * std::log2(static_cast<double>(tree.size()) + 1.0);
    assert(tree.height() <= bound);

    // Deret terurut: tree tetap seimbang.
    RedBlackTree<int> sorted;
    for (int i = 0; i < 1000; i++) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%05d", i);
        sorted.insert(buf, i);
    }
    assert(sorted.isValid());
    assert(sorted.height() <= 2.0 * std::log2(1001.0));

    std::shuffle(keys.begin(), keys.end(), rng);
    for (std::size_t i = 0; i < keys.size(); i++) {
        assert(tree.remove(keys[i]));
        assert(tree.isValid());
        assert(tree.search(keys[i]) == nullptr);
    }
    assert(tree.size() == 0);

    // Dictionary: pencarian tidak peka huruf besar dan arti duplikat digabung.
    Dictionary dict;
    dict.add("moon", "bulan", WordType::Normal);
    dict.add("month", "bulan", WordType::Normal);
    dict.add("Coin", "koin", WordType::FlipCoin);
    assert(dict.find(Direction::EnToId, "MOON")->value.meaning == "bulan");
    assert(dict.find(Direction::IdToEn, "bulan")->value.meaning == "moon, month");
    assert(dict.find(Direction::IdToEn, "koin")->value.type == WordType::FlipCoin);
    assert(dict.find(Direction::EnToId, "tidakada") == nullptr);

    auto words = dict.list(Direction::EnToId, "");
    assert(words.size() == 3 && words[0]->key == "coin" && words[2]->key == "moon");

    int loaded = dict.load("assets/kamus.txt");
    assert(loaded > 100);

    std::puts("Semua tes lulus.");
    return 0;
}
