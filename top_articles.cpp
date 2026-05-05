#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <curl/curl.h>
#include <sstream>
#include <cctype>

using namespace std;

// Structure to hold article data
struct Article {
    string name;
    long long num_comments;
};

// Callback function for libcurl to store response in a string
size_t WriteCallback(void *contents, size_t size, size_t nmemb, string *userp) {
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

// Helper to trim whitespace from strings
string trim(const string &str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

// Lightweight JSON string extractor
// Finds "key": "value" or "key": number
string extractJsonValue(const string &json, const string &key) {
    string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    
    if (keyPos == string::npos) return "";
    
    // Move past the key and find the colon
    size_t colonPos = json.find(':', keyPos + searchKey.length());
    if (colonPos == string::npos) return "";
    
    // Move past the colon
    size_t valStart = colonPos + 1;
    
    // Skip whitespace
    while (valStart < json.length() && isspace(json[valStart])) {
        valStart++;
    }
    
    if (valStart >= json.length()) return "";
    
    // Check if value is null
    if (json.substr(valStart, 4) == "null") {
        return "";
    }
    
    // Check if value is a string
    if (json[valStart] == '"') {
        size_t startQuote = valStart + 1;
        size_t endQuote = json.find('"', startQuote);
        if (endQuote == string::npos) return "";
        
        // Handle escaped quotes simply by finding the next unescaped quote
        // For this specific API, simple extraction usually works, 
        // but let's be safe for standard JSON strings.
        string result = json.substr(startQuote, endQuote - startQuote);
        
        // Unescape basic JSON characters if necessary
        string unescaped;
        for (size_t i = 0; i < result.length(); ++i) {
            if (result[i] == '\\' && i + 1 < result.length()) {
                char next = result[i+1];
                if (next == '"' || next == '\\') {
                    unescaped += next;
                    i++; // Skip next char
                } else {
                    unescaped += result[i];
                }
            } else {
                unescaped += result[i];
            }
        }
        return unescaped;
    } 
    // Check if value is a number
    else {
        size_t valEnd = valStart;
        while (valEnd < json.length() && (isdigit(json[valEnd]) || json[valEnd] == '-' || json[valEnd] == '.')) {
            valEnd++;
        }
        return json.substr(valStart, valEnd - valStart);
    }
}

// Function to fetch all articles and return top N names
vector<string> topArticles(int limit) {
    vector<Article> articles;
    CURL *curl;
    CURLcode res;
    int page = 1;
    int totalPages = 1;
    
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    while (page <= totalPages) {
        string url = "https://jsonmock.hackerrank.com/api/articles?page=" + to_string(page);
        
        curl = curl_easy_init();
        if (curl) {
            string responseBuffer;
            
            // Set libcurl options
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBuffer);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L); // 15 second timeout
            
            res = curl_easy_perform(curl);
            
            if (res == CURLE_OK) {
                // Parse total_pages from the first request
                if (page == 1) {
                    string tpStr = extractJsonValue(responseBuffer, "total_pages");
                    if (!tpStr.empty()) {
                        try {
                            totalPages = stoi(tpStr);
                        } catch (...) {
                            totalPages = 1;
                        }
                    }
                }
                
                // Extract individual articles from the "data" array
                // We look for objects within the data array
                size_t dataKeyPos = responseBuffer.find("\"data\"");
                if (dataKeyPos != string::npos) {
                    size_t arrayStart = responseBuffer.find('[', dataKeyPos);
                    if (arrayStart != string::npos) {
                        // Iterate through the array to find objects
                        size_t searchPos = arrayStart + 1;
                        while (searchPos < responseBuffer.length()) {
                            // Find next object start
                            size_t objStart = responseBuffer.find('{', searchPos);
                            
                            // Check if we are still inside the data array
                            // A simple check: if we hit ']' before '{', we are done
                            size_t arrayEndCheck = responseBuffer.find(']', searchPos);
                            if (objStart == string::npos || (arrayEndCheck != string::npos && objStart > arrayEndCheck)) {
                                break;
                            }
                            
                            // Find matching closing brace for this object
                            // Note: This simple brace matching assumes no nested objects with braces 
                            // in the fields we care about, or that nested braces are handled.
                            // For robustness, we can look for the next '}' at the same depth.
                            // However, given the structure, finding the next '}' after 'title'/'num_comments' is usually safe.
                            
                            // Let's find the end of this object by counting braces
                            int braceCount = 0;
                            size_t objEnd = objStart;
                            for (size_t i = objStart; i < responseBuffer.length(); ++i) {
                                if (responseBuffer[i] == '{') braceCount++;
                                else if (responseBuffer[i] == '}') braceCount--;
                                
                                if (braceCount == 0) {
                                    objEnd = i;
                                    break;
                                }
                            }
                            
                            if (objEnd == objStart) break; // Malformed
                            
                            string objStr = responseBuffer.substr(objStart, objEnd - objStart + 1);
                            
                            // Extract fields
                            string title = extractJsonValue(objStr, "title");
                            string storyTitle = extractJsonValue(objStr, "story_title");
                            string commentsStr = extractJsonValue(objStr, "num_comments");
                            
                            // Determine name
                            string name = "";
                            if (!title.empty()) {
                                name = title;
                            } else if (!storyTitle.empty()) {
                                name = storyTitle;
                            }
                            
                            // If we have a valid name, process it
                            if (!name.empty()) {
                                long long comments = 0;
                                if (!commentsStr.empty()) {
                                    try {
                                        comments = stoll(commentsStr);
                                    } catch (...) {
                                        comments = 0;
                                    }
                                }
                                articles.push_back({name, comments});
                            }
                            
                            // Move search position past this object
                            searchPos = objEnd + 1;
                        }
                    }
                }
            } else {
                // Handle error if needed
                cerr << "Failed to fetch page " << page << endl;
            }
            
            curl_easy_cleanup(curl);
        }
        page++;
    }
    
    curl_global_cleanup();
    
    // Sort articles
    // 1. Decreasing by num_comments
    // 2. Alphabetically decreasing by name (Z -> A)
    sort(articles.begin(), articles.end(), [](const Article &a, const Article &b) {
        if (a.num_comments != b.num_comments) {
            return a.num_comments > b.num_comments;
        }
        return a.name > b.name;
    });
    
    // Collect top 'limit' names
    vector<string> result;
    for (int i = 0; i < limit && i < articles.size(); i++) {
        result.push_back(articles[i].name);
    }
    
    return result;
}

// Main function for local testing
int main() {
    // Example usage
    int limit = 5;
    vector<string> top = topArticles(limit);
    
    cout << "Top " << limit << " articles:" << endl;
    for (const string &name : top) {
        cout << name << endl;
    }
    
    return 0;
}


// run 
// g++ -o top_articles top_articles.cpp -lcurl
// ./top_articles


 //output
// Top 5 articles:
// UK votes to leave EU
// F.C.C. Repeals Net Neutrality Rules
// EU approves internet copyright law, including ‘link tax’ and ‘upload filter’
// Switch from Chrome to Firefox
// W3C abandons consensus, standardizes DRM, EFF resigns