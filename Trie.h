#ifndef TRIE_H
#define TRIE_H

#include "ApiClient.h"
#include <string>
#include <vector>
#include <memory>
#include <fstream>

struct TrieNode {
    // Fixed array instead of std::map — O(1) child lookup, cache-friendly
    std::unique_ptr<TrieNode> children[26];
    int score = 0;
    int maxScoreBelow = 0;  // Enables DFS pruning in getTopN
    bool isEndOfWord = false;
    std::string word;       // Full word stored at leaf for easy collection
};

class Trie {
private:
    std::unique_ptr<TrieNode> root;

    void saveRecursive(TrieNode* node, std::ofstream& file);

public:
    Trie() : root(std::make_unique<TrieNode>()) {}

    void insert(const std::string& word, int score);
    std::vector<WordResult> getTopN(const std::string& prefix, int n);

    void load(const std::string& filename);
    void save(const std::string& filename);
};

#endif