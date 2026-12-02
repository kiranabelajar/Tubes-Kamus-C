#pragma once

#include <string>
#include <vector>

#include "RedBlackTree.hpp"

enum class Direction { EnToId, IdToEn };

// Jenis kata: kata biasa, easter egg, prosedur, atau aplikasi tertanam.
enum class WordType {
    Normal,
    EasterEgg,
    FlipCoin,
    RollDice,
    Spinner,
    Stopwatch,
    Calculator
};

struct Entry {
    std::string meaning;
    WordType type = WordType::Normal;
};

// Dua Red-Black Tree: satu untuk EN -> ID dan satu untuk ID -> EN.
class Dictionary {
public:
    using Tree = RedBlackTree<Entry>;
    using Node = Tree::Node;

    // Format baris: english|indonesia|TIPE. Mengembalikan jumlah baris, -1 jika file gagal dibuka.
    int load(const std::string& path);
    void add(const std::string& english, const std::string& indonesian, WordType type);

    const Node* find(Direction dir, const std::string& word) const;
    bool remove(Direction dir, const std::string& word);

    // Kata terurut A-Z (in-order), difilter jika filter tidak kosong.
    std::vector<const Node*> list(Direction dir, const std::string& filter) const;

    std::size_t size(Direction dir) const { return tree(dir).size(); }
    int height(Direction dir) const { return tree(dir).height(); }

private:
    Tree enToId;
    Tree idToEn;

    const Tree& tree(Direction dir) const { return dir == Direction::EnToId ? enToId : idToEn; }
    Tree& tree(Direction dir) { return dir == Direction::EnToId ? enToId : idToEn; }
    static void addTo(Tree& target, const std::string& key, const std::string& meaning, WordType type);
};
