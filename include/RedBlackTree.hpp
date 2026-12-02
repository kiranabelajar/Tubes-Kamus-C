#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <utility>

// Red-Black Tree sesuai materi: node punya parent, isRed, key, left, right.
// Semua anak NIL memakai satu node sentinel berwarna hitam.
template <typename V>
class RedBlackTree {
public:
    struct Node {
        Node* parent;
        bool isRed;
        std::string key;
        V value;
        Node* left;
        Node* right;

        Node(std::string k, V v, bool red)
            : parent(nullptr), isRed(red), key(std::move(k)), value(std::move(v)),
              left(nullptr), right(nullptr) {}
    };

    RedBlackTree() : nil(new Node("", V{}, false)), root(nil), count(0) {
        nil->parent = nil->left = nil->right = nil;
    }
    ~RedBlackTree() {
        clear();
        delete nil;
    }
    RedBlackTree(const RedBlackTree&) = delete;
    RedBlackTree& operator=(const RedBlackTree&) = delete;

    // Mengembalikan node dengan key tsb. inserted = false jika key sudah ada.
    Node* insert(const std::string& key, const V& value, bool* inserted = nullptr) {
        Node* parent = nil;
        Node* cur = root;
        while (cur != nil) {
            parent = cur;
            if (key == cur->key) {
                if (inserted) *inserted = false;
                return cur;
            }
            cur = (key < cur->key) ? cur->left : cur->right;
        }

        Node* node = new Node(key, value, true); // node baru selalu merah
        node->parent = parent;
        node->left = node->right = nil;
        if (parent == nil) root = node;
        else if (key < parent->key) parent->left = node;
        else parent->right = node;

        count++;
        fixInsert(node);
        if (inserted) *inserted = true;
        return node;
    }

    // nullptr jika tidak ditemukan.
    Node* search(const std::string& key) const {
        Node* cur = root;
        while (cur != nil) {
            if (key == cur->key) return cur;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return nullptr;
    }

    bool remove(const std::string& key) {
        Node* z = search(key);
        if (!z) return false;

        Node* y = z;
        bool yWasRed = y->isRed;
        Node* x;
        if (z->left == nil) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == nil) {
            x = z->left;
            transplant(z, z->left);
        } else {
            // pengganti: node paling kiri bawah dari anak kanan
            y = minimum(z->right);
            yWasRed = y->isRed;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->isRed = z->isRed;
        }
        delete z;
        count--;
        if (!yWasRed) fixDelete(x);
        return true;
    }

    void clear() {
        destroy(root);
        root = nil;
        count = 0;
    }

    // Traversal in-order: key terurut A-Z.
    void inorder(const std::function<void(const Node&)>& visit) const { inorder(root, visit); }

    std::size_t size() const { return count; }
    int height() const { return height(root); }

    // Memeriksa semua aturan Red-Black Tree (dipakai untuk pengujian).
    bool isValid() const {
        if (root->isRed || nil->isRed) return false;
        int blackHeight = 0;
        return check(root, nullptr, nullptr, blackHeight);
    }

private:
    Node* nil;
    Node* root;
    std::size_t count;

    void rotateToLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != nil) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == nil) root = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void rotateToRight(Node* x) {
        Node* y = x->left;
        x->left = y->right;
        if (y->right != nil) y->right->parent = x;
        y->parent = x->parent;
        if (x->parent == nil) root = y;
        else if (x == x->parent->right) x->parent->right = y;
        else x->parent->left = y;
        y->right = x;
        x->parent = y;
    }

    void fixInsert(Node* node) {
        while (node != root && node->parent->isRed) {
            if (node->parent == node->parent->parent->left) {
                Node* uncle = node->parent->parent->right;
                if (uncle->isRed) {
                    uncle->isRed = false;
                    node->parent->isRed = false;
                    node->parent->parent->isRed = true;
                    node = node->parent->parent;
                } else {
                    if (node == node->parent->right) {
                        node = node->parent;
                        rotateToLeft(node);
                    }
                    node->parent->isRed = false;
                    node->parent->parent->isRed = true;
                    rotateToRight(node->parent->parent);
                }
            } else {
                Node* uncle = node->parent->parent->left;
                if (uncle->isRed) {
                    uncle->isRed = false;
                    node->parent->isRed = false;
                    node->parent->parent->isRed = true;
                    node = node->parent->parent;
                } else {
                    if (node == node->parent->left) {
                        node = node->parent;
                        rotateToRight(node);
                    }
                    node->parent->isRed = false;
                    node->parent->parent->isRed = true;
                    rotateToLeft(node->parent->parent);
                }
            }
        }
        root->isRed = false;
    }

    void fixDelete(Node* node) {
        while (node != root && !node->isRed) {
            if (node == node->parent->left) {
                Node* sibling = node->parent->right;
                if (sibling->isRed) {
                    sibling->isRed = false;
                    node->parent->isRed = true;
                    rotateToLeft(node->parent);
                    sibling = node->parent->right;
                }
                if (!sibling->left->isRed && !sibling->right->isRed) {
                    sibling->isRed = true;
                    node = node->parent;
                } else {
                    if (!sibling->right->isRed) {
                        sibling->left->isRed = false;
                        sibling->isRed = true;
                        rotateToRight(sibling);
                        sibling = node->parent->right;
                    }
                    sibling->isRed = node->parent->isRed;
                    node->parent->isRed = false;
                    sibling->right->isRed = false;
                    rotateToLeft(node->parent);
                    node = root;
                }
            } else {
                Node* sibling = node->parent->left;
                if (sibling->isRed) {
                    sibling->isRed = false;
                    node->parent->isRed = true;
                    rotateToRight(node->parent);
                    sibling = node->parent->left;
                }
                if (!sibling->left->isRed && !sibling->right->isRed) {
                    sibling->isRed = true;
                    node = node->parent;
                } else {
                    if (!sibling->left->isRed) {
                        sibling->right->isRed = false;
                        sibling->isRed = true;
                        rotateToLeft(sibling);
                        sibling = node->parent->left;
                    }
                    sibling->isRed = node->parent->isRed;
                    node->parent->isRed = false;
                    sibling->left->isRed = false;
                    rotateToRight(node->parent);
                    node = root;
                }
            }
        }
        node->isRed = false;
    }

    void transplant(Node* u, Node* v) {
        if (u->parent == nil) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        v->parent = u->parent;
    }

    Node* minimum(Node* node) const {
        while (node->left != nil) node = node->left;
        return node;
    }

    void destroy(Node* node) {
        if (node == nil) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    void inorder(Node* node, const std::function<void(const Node&)>& visit) const {
        if (node == nil) return;
        inorder(node->left, visit);
        visit(*node);
        inorder(node->right, visit);
    }

    int height(Node* node) const {
        if (node == nil) return 0;
        int l = height(node->left);
        int r = height(node->right);
        return 1 + (l > r ? l : r);
    }

    bool check(Node* node, const std::string* lo, const std::string* hi, int& blackHeight) const {
        if (node == nil) {
            blackHeight = 1;
            return true;
        }
        if (lo && node->key <= *lo) return false;
        if (hi && node->key >= *hi) return false;
        if (node->left != nil && node->left->parent != node) return false;
        if (node->right != nil && node->right->parent != node) return false;
        if (node->isRed && (node->left->isRed || node->right->isRed)) return false;

        int lb = 0, rb = 0;
        if (!check(node->left, lo, &node->key, lb)) return false;
        if (!check(node->right, &node->key, hi, rb)) return false;
        if (lb != rb) return false;
        blackHeight = lb + (node->isRed ? 0 : 1);
        return true;
    }
};
