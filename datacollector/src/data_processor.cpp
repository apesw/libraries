#include "data_processor.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

DataProcessor::DataProcessor() {}

std::string DataProcessor::normalize(const std::string& text) {
    std::string result = text;
    
    result = removeControlCharacters_(result);
    result = normalizeUnicode_(result);
    result = removeHtmlEntities_(result);
    result = normalizeWhitespace_(result);
    
    return result;
}

DataRecord DataProcessor::processRecord(const DataRecord& record, const CrawlConfig& config) {
    DataRecord processed = record;
    
    processed.content = normalize(processed.content);
    processed.title = normalize(processed.title);
    processed.content = truncateIfNeeded_(processed.content, config.maxContentSize);
    
    return processed;
}

std::vector<DataRecord> DataProcessor::processBatch(const std::vector<DataRecord>& batch, const CrawlConfig& config) {
    std::vector<DataRecord> processed;
    
    lastStats_.totalRecords = batch.size();
    lastStats_.processedRecords = 0;
    lastStats_.totalCharsRemoved = 0;
    lastStats_.totalCharsNormalized = 0;
    
    for (size_t i = 0; i < batch.size(); ++i) {
        if (onProgress_) onProgress_(i + 1, batch.size());
        
        int beforeSize = batch[i].content.size();
        DataRecord record = processRecord(batch[i], config);
        int afterSize = record.content.size();
        
        lastStats_.totalCharsRemoved += (beforeSize - afterSize);
        lastStats_.totalCharsNormalized += afterSize;
        lastStats_.processedRecords++;
        
        processed.push_back(record);
    }
    
    if (lastStats_.totalRecords > 0) {
        lastStats_.avgCompressionRatio = 
            (double)lastStats_.totalCharsRemoved / 
            (lastStats_.totalCharsRemoved + lastStats_.totalCharsNormalized);
    }
    
    return processed;
}

std::string DataProcessor::removeControlCharacters_(const std::string& text) {
    std::string result;
    
    for (unsigned char c : text) {
        if (c < 32) {
            if (c == '\n' || c == '\r' || c == '\t') {
                result.push_back(c);
            }
        } else {
            result.push_back(c);
        }
    }
    
    return result;
}

std::string DataProcessor::normalizeWhitespace_(const std::string& text) {
    std::string result = text;
    
    // Replace multiple spaces with single space
    size_t pos = 0;
    while ((pos = result.find("  ", pos)) != std::string::npos) {
        result.erase(pos, 1);
    }
    
    // Normalize line endings
    pos = 0;
    while ((pos = result.find("\r\n", pos)) != std::string::npos) {
        result.replace(pos, 2, "\n");
    }
    pos = 0;
    while ((pos = result.find("\r", pos)) != std::string::npos) {
        result.replace(pos, 1, "\n");
    }
    
    // Trim leading/trailing whitespace
    size_t start = result.find_first_not_of(" \t\n\r");
    size_t end = result.find_last_not_of(" \t\n\r");
    
    if (start == std::string::npos) return "";
    return result.substr(start, end - start + 1);
}

std::string DataProcessor::normalizeUnicode_(const std::string& text) {
    std::string result = text;
    
    // Simple approach: skip multi-byte UTF-8 sequences for zero-width chars
    // This is a simplified version - for production use proper Unicode library
    
    return result;
}

std::string DataProcessor::removeHtmlEntities_(const std::string& text) {
    std::string result = text;
    
    // Common HTML entities
    size_t pos = 0;
    while ((pos = result.find("&nbsp;", pos)) != std::string::npos) {
        result.replace(pos, 6, " ");
    }
    pos = 0;
    while ((pos = result.find("&lt;", pos)) != std::string::npos) {
        result.replace(pos, 4, "<");
    }
    pos = 0;
    while ((pos = result.find("&gt;", pos)) != std::string::npos) {
        result.replace(pos, 4, ">");
    }
    pos = 0;
    while ((pos = result.find("&amp;", pos)) != std::string::npos) {
        result.replace(pos, 5, "&");
    }
    pos = 0;
    while ((pos = result.find("&quot;", pos)) != std::string::npos) {
        result.replace(pos, 6, "\"");
    }
    pos = 0;
    while ((pos = result.find("&apos;", pos)) != std::string::npos) {
        result.replace(pos, 6, "'");
    }
    
    // Remove HTML tags
    pos = 0;
    while ((pos = result.find("<", pos)) != std::string::npos) {
        size_t end = result.find(">", pos);
        if (end != std::string::npos) {
            result.erase(pos, end - pos + 1);
        } else {
            break;
        }
    }
    
    return result;
}

std::string DataProcessor::truncateIfNeeded_(const std::string& text, int maxSize) {
    if (static_cast<int>(text.size()) <= maxSize) {
        return text;
    }
    
    std::string truncated = text.substr(0, maxSize);
    size_t lastSpace = truncated.rfind(' ');
    
    if (lastSpace != std::string::npos && lastSpace > maxSize * 0.8) {
        truncated = truncated.substr(0, lastSpace);
    } else {
        truncated = truncated.substr(0, maxSize);
    }
    
    // Trim trailing whitespace
    size_t end = truncated.find_last_not_of(" \t\n\r");
    if (end != std::string::npos) {
        return truncated.substr(0, end + 1) + "...";
    }
    return truncated + "...";
}
