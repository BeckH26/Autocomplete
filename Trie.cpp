#include "Trie.h"
#include <fstream>
#include <algorithm>
#include <functional>
#include <queue>
#include <iostream>

void Trie::insert(const std::string& word, int score) {
    TrieNode* curr = root.get();

    std::vector<TrieNode*> path;
    path.reserve(word.size());

    for (char c : word) {
        if (c < 'a' || c > 'z') return;
        int idx = c - 'a';
        path.push_back(curr);
        if (!curr->children[idx]) {
            curr->children[idx] = std::make_unique<TrieNode>();
        }
        curr = curr->children[idx].get();
    }

    curr->isEndOfWord = true;
    curr->word = word;

    curr->score = std::max(curr->score, score);

    int effectiveScore = curr->score;
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        if ((*it)->maxScoreBelow >= effectiveScore) break;
        (*it)->maxScoreBelow = effectiveScore;
    }
}

std::vector<WordResult> Trie::getTopN(const std::string& prefix, int n) {
    TrieNode* curr = root.get();

    for (char c : prefix) {
        if (c < 'a' || c > 'z') return {};
        int idx = c - 'a';
        if (!curr->children[idx]) return {};
        curr = curr->children[idx].get();
    }

    auto cmp = [](const WordResult& a, const WordResult& b) {
        return a.score > b.score;
    };
    std::priority_queue<WordResult, std::vector<WordResult>, decltype(cmp)> heap(cmp);

    std::function<void(TrieNode*)> dfs = [&](TrieNode* node) {
        if ((int)heap.size() == n && node->maxScoreBelow <= heap.top().score) {
            return;
        }

        if (node->isEndOfWord) {
            heap.push({node->word, node->score});
            if ((int)heap.size() > n) heap.pop(); // evict the lowest scorer
        }

        for (int i = 0; i < 26; ++i) {
            if (node->children[i]) {
                dfs(node->children[i].get());
            }
        }
    };
    dfs(curr);

    std::vector<WordResult> results;
    results.reserve(heap.size());
    while (!heap.empty()) {
        results.push_back(heap.top());
        heap.pop();
    }
    std::reverse(results.begin(), results.end());
    return results;
}



void Trie::save(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for saving: " << filename << std::endl;
        return;
    }
    saveRecursive(root.get(), file);
}

void Trie::saveRecursive(TrieNode* node, std::ofstream& file) {
    if (!node) return;
    if (node->isEndOfWord) {
        file << node->word << "," << node->score << "\n";
    }
    for (int i = 0; i < 26; ++i) {
        if (node->children[i]) {
            saveRecursive(node->children[i].get(), file);
        }
    }
}

void Trie::load(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "No existing cache found. Starting fresh." << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        size_t comma = line.find(',');
        if (comma != std::string::npos) {
            std::string w = line.substr(0, comma);
            std::string scoreStr = line.substr(comma + 1);
            try {
                int s = std::stoi(scoreStr);
                insert(w, s);
            } catch (...) {
                continue;
            }
        }
    }
}