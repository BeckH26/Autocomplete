#include "ApiClient.h"
#include <curl/curl.h>
#include <iostream>

// Helper to handle curl's write callback
size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::vector<WordResult> ApiClient::fetchFromApi(const std::string& prefix) {
    std::vector<WordResult> results;
    CURL* curl = curl_easy_init();
    if (!curl) return results;

    std::string url = "https://api.datamuse.com/words?sp=" + prefix + "*&md=f";
    std::string readBuffer;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res == CURLE_OK) {
        // Simple manual parsing for Datamuse JSON format [{"word":"...","score":...}]
        size_t pos = 0;
        while ((pos = readBuffer.find("\"word\":\"", pos)) != std::string::npos) {
            pos += 8;
            size_t endWord = readBuffer.find("\"", pos);
            std::string word = readBuffer.substr(pos, endWord - pos);
            
            size_t scorePos = readBuffer.find("\"score\":", endWord);
            scorePos += 8;
            size_t endScore = readBuffer.find_first_of(",}]", scorePos);
            int score = std::stoi(readBuffer.substr(scorePos, endScore - scorePos));
            
            results.push_back({word, score});
            pos = endScore;
        }
    }
    return results;
}