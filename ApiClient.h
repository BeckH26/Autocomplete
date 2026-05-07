#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <string>
#include <vector>

// Centralized struct definition to prevent redefinition errors
struct WordResult {
    std::string word;
    int score;

};

class ApiClient {
public:
    // Fetches words related to a prefix from Datamuse
    static std::vector<WordResult> fetchFromApi(const std::string& prefix);
};

#endif