#ifndef DATA_RECORD_H
#define DATA_RECORD_H

#include <ctime>
#include <string>

struct DataRecord {
    std::string url;              // Source URL
    std::string title;            // Page title/headline
    std::string content;          // Page content (cleaned text)
    std::string contentHash;      // SHA256 hash of content (for deduplication)
    std::time_t timestamp;      // When this was collected
    std::string source;           // "wikipedia", "scholar", etc.
    int validationScore;      // 0-100 quality score after validation
    bool isDuplicate;         // Whether this is a duplicate
    
    // Constructor
    DataRecord() 
        : validationScore(0), isDuplicate(false) {}
    
    // Check if this record is valid (has content)
    bool isValid() const {
        return !content.empty() && !title.empty() && !url.empty();
    }
    
    // Get content size in bytes
    int getContentSize() const {
        return content.size();
    }
};

#endif // DATA_RECORD_H