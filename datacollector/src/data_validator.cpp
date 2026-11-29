#include "data_validator.hpp"

#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cctype>

// SHA256 implementation (simple version - for production use a proper library)
#include <string>
#include <cstring>

// Simple SHA256 hash computation (truncated for brevity - in production use a proper crypto library)
static std::string sha256(const std::string& input) {
    // This is a placeholder - in production, use OpenSSL or similar
    // For now, return a mock hash based on content
    std::hash<std::string> hasher;
    size_t hash_value = hasher(input);
    std::stringstream ss;
    ss << std::hex << hash_value;
    return ss.str();
}

DataValidator::DataValidator() {
}

bool DataValidator::validateRecord(DataRecord& record, const CrawlConfig& config) {
    // Stage 1: Format validation
    if (!validateFormat_(record)) {
        if (onFailed_) onFailed_("Invalid format - missing required fields");
        return false;
    }
    
    // Stage 2: Content validation
    if (!validateContent_(record, config)) {
        return false;
    }
    
    // Stage 3: Duplication detection
    if (config.deduplicationEnabled) {
        if (!validateDuplication_(record)) {
            return false;
        }
    }
    
    record.validationScore = 100;
    return true;
}

std::vector<DataRecord> DataValidator::validateBatch(const std::vector<DataRecord>& batch, const CrawlConfig& config) {
    std::vector<DataRecord> validRecords;
    
    lastStats_.totalRecords = batch.size();
    lastStats_.validRecords = 0;
    lastStats_.invalidRecords = 0;
    lastStats_.duplicateRecords = 0;
    lastStats_.oversizedRecords = 0;
    lastStats_.undersizedRecords = 0;
    
    for (size_t i = 0; i < batch.size(); ++i) {
        DataRecord record = batch[i];
        
        if (onProgress_) onProgress_(i + 1, batch.size());
        
        if (validateRecord(record, config)) {
            validRecords.push_back(record);
            lastStats_.validRecords++;
        } else {
            lastStats_.invalidRecords++;
            if (record.isDuplicate) {
                lastStats_.duplicateRecords++;
            } else if (record.getContentSize() > config.maxContentSize) {
                lastStats_.oversizedRecords++;
            } else if (record.getContentSize() < config.minContentSize) {
                lastStats_.undersizedRecords++;
            }
        }
    }
    
    return validRecords;
}

void DataValidator::setSeenHashes(const std::vector<std::string>& hashes) {
    seenHashes_ = hashes;
}

bool DataValidator::validateFormat_(const DataRecord& record) {
    if (record.url.empty()) {
        return false;
    }
    if (record.title.empty()) {
        return false;
    }
    if (record.content.empty()) {
        return false;
    }
    return true;
}

bool DataValidator::validateContent_(DataRecord& record, const CrawlConfig& config) {
    int contentSize = record.getContentSize();
    
    // Check size bounds
    if (contentSize < config.minContentSize) {
        lastStats_.undersizedRecords++;
        return false;
    }
    if (contentSize > config.maxContentSize) {
        lastStats_.oversizedRecords++;
        return false;
    }
    
    // Check encoding
    if (!isValidEncoding_(record.content)) {
        if (onFailed_) onFailed_("Invalid character encoding");
        return false;
    }
    
    // Check for suspicious patterns (spam, bot-generated content)
    if (containsSuspiciousPatterns_(record.content)) {
        if (onFailed_) onFailed_("Content contains suspicious patterns");
        return false;
    }
    
    // Compute content hash
    record.contentHash = computeHash_(record.content);
    
    return true;
}

bool DataValidator::validateDuplication_(DataRecord& record) {
    if (std::find(seenHashes_.begin(), seenHashes_.end(), record.contentHash) != seenHashes_.end()) {
        record.isDuplicate = true;
        return false;
    }
    
    seenHashes_.push_back(record.contentHash);
    return true;
}

std::string DataValidator::computeHash_(const std::string& content) {
    return sha256(content);
}

bool DataValidator::isValidEncoding_(const std::string& text) {
    // Check for excessive control characters
    int controlChars = 0;
    for (unsigned char c : text) {
        if (c < 32 && c != '\t' && c != '\n' && c != '\r') {
            controlChars++;
        }
    }
    
    // Allow some control chars (tabs, newlines) but flag excessive ones
    return controlChars < static_cast<int>(text.size() * 0.1);
}

bool DataValidator::containsSuspiciousPatterns_(const std::string& text) {
    // Check for excessive repetition (spam indicator)
    for (size_t i = 0; i + 20 < text.size(); ++i) {
        if (text[i] != '\0') {
            bool repeated = true;
            for (int j = 1; j < 20; ++j) {
                if (text[i + j] != text[i]) {
                    repeated = false;
                    break;
                }
            }
            if (repeated) {
                return true;
            }
        }
    }
    
    // Check for excessive URLs
    int urlCount = 0;
    size_t pos = 0;
    while ((pos = text.find("http://", pos)) != std::string::npos) {
        urlCount++;
        pos += 7;
    }
    pos = 0;
    while ((pos = text.find("https://", pos)) != std::string::npos) {
        urlCount++;
        pos += 8;
    }
    if (urlCount > static_cast<int>(text.size() / 100)) {
        return true;
    }
    
    // Check for excessive whitespace
    int spaces = 0;
    for (char c : text) {
        if (c == ' ') spaces++;
    }
    if (spaces > static_cast<int>(text.size() * 0.5)) {
        return true;
    }
    
    return false;
}
