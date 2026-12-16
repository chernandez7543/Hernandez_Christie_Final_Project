indexex.hpp

#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <random>
#include <string>
#include <utility>

class SceneIndex {
    using Key = std::pair<std::string, std::string>; // title, scene ID
    struct Node {
        Key key;
        int height = 1;
        std::unique_ptr<Node> left, right;
        explicit Node(const Key& value) : key(value) {}
    };
    using Link = std::unique_ptr<Node>;
    Link root;

    static int height(const Link& node) { return node ? node->height : 0; }

    static void update(Node& node) {
        node.height = 1 + std::max(height(node.left), height(node.right));
    }

    static int balance(const Node& node) {
        return height(node.left) - height(node.right);
    }

    static void rotateLeft(Link& node) {
        auto pivot = std::move(node->right);
        node->right = std::move(pivot->left);
        update(*node);
        pivot->left = std::move(node);
        update(*pivot);
        node = std::move(pivot);
    }

    static void rotateRight(Link& node) {
        auto pivot = std::move(node->left);
        node->left = std::move(pivot->right);
        update(*node);
        pivot->right = std::move(node);
        update(*pivot);
        node = std::move(pivot);
    }

    static void insert(Link& node, const Key& key) {
        if (!node) {
            node = std::make_unique<Node>(key);
            return;
        }

        if (key < node->key) insert(node->left, key);
        else insert(node->right, key);
        update(*node);

        if (balance(*node) > 1) {
            if (balance(*node->left) < 0) rotateLeft(node->left);
            rotateRight(node);
        } else if (balance(*node) < -1) {
            if (balance(*node->right) > 0) rotateRight(node->right);
            rotateLeft(node);
        }
    }

    template<class Print>
    static void matching(const Node* node, const std::string& prefix, Print& print) {
        if (!node) return;
        const int comparison = node->key.first.compare(0, prefix.size(), prefix);
        if (comparison >= 0) matching(node->left.get(), prefix, print);
        if (comparison == 0) print(node->key.first, node->key.second);
        if (comparison <= 0) matching(node->right.get(), prefix, print);
    }

public:
    void add(const std::string& title, const std::string& id) {
        insert(root, {title, id});
    }

    template<class Print>
    void matching(const std::string& prefix, Print print) const {
        matching(root.get(), prefix, print);
    }
};

class RevisionHistory {
    struct Node {
        std::size_t number;
        std::string note;
        std::mt19937::result_type priority;
        std::unique_ptr<Node> left, right;
        Node(std::size_t number, const std::string& note, std::mt19937::result_type priority)
            : number(number), note(note), priority(priority) {}
    };
    using Link = std::unique_ptr<Node>;
    Link root;
    std::size_t latest = 0;

    // New revision numbers always increase, so insertion descends right.
    static void append(Link& node, Link revision) {
        if (!node) {
            node = std::move(revision);
            return;
        }

        append(node->right, std::move(revision));
        if (node->right->priority < node->priority) {
            auto pivot = std::move(node->right);
            node->right = std::move(pivot->left);
            pivot->left = std::move(node);
            node = std::move(pivot);
        }
    }

    template<class Print>
    static void range(const Node* node, std::size_t first, std::size_t last, Print& print) {
        if (!node) return;
        if (node->number > first) range(node->left.get(), first, last, print);
        if (first <= node->number && node->number <= last) print(node->number, node->note);
        if (node->number < last) range(node->right.get(), first, last, print);
    }

public:
    std::size_t add(const std::string& note, std::mt19937& random) {
        append(root, std::make_unique<Node>(latest + 1, note, random()));
        return ++latest;
    }

    template<class Print>
    void range(std::size_t first, std::size_t last, Print print) const {
        range(root.get(), first, last, print);
    }
};
