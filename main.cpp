#include "Trie.h"
#include "ApiClient.h"
#include <iostream>
#include <vector>
#include <string>

int main() {
    Trie cache;
    const std::string cacheFile = "autocomplete_cache.txt";

    cache.load(cacheFile);
    std::cout << "--- Autocomplete System Initialized ---" << std::endl;
    std::cout << "Knowledge base: " << cache.getTopN("", 10000).size() << " words." << std::endl;

    std::string userInput;
    while (true) {
        std::cout << "\nEnter prefix (or 'exit'): ";
        if (!(std::cin >> userInput) || userInput == "exit") break;

        std::vector<WordResult> results = cache.getTopN(userInput, 5);

        if (results.size() < 5) {
            std::cout << "[Fetching fresh cloud data...]" << std::endl;
            auto freshData = ApiClient::fetchFromApi(userInput);
            for (const auto& res : freshData) {
                cache.insert(res.word, res.score);
            }
            results = cache.getTopN(userInput, 5);
        }

        if (results.empty()) {
            std::cout << "No suggestions found for '" << userInput << "'." << std::endl;
        } else {
            std::cout << "Top Suggestions:" << std::endl;
            for (const auto& res : results) {
                std::cout << " - " << res.word << " (Freq: " << res.score << ")" << std::endl;
            }
        }
    }

    std::cout << "\nSaving session to " << cacheFile << "..." << std::endl;
    cache.save(cacheFile);
    std::cout << "Done. Goodbye!" << std::endl;

    return 0;
}