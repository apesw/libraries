#ifndef DATA_PROCESSOR_HPP
#define DATA_PROCESSOR_HPP

#include <vector>
#include <string>
#include <functional>

#include "data_record.hpp"
#include "crawl_config.hpp"

class DataProcessor {
    public:
        using ProgressCallback = std::function<void(int current, int total)>;

        DataProcessor();
        std::string normalize(const std::string& text);
        DataRecord processRecord(const DataRecord& record, const CrawlConfig& config);

        std::vector<DataRecord> processBatch(const std::vector<DataRecord>& batch, const CrawlConfig& config);

        struct ProcessingStats {
            int totalRecords = 0;
            int processedRecords = 0;
            int totalCharsRemoved = 0;
            int totalCharsNormalized = 0;
            double avgCompressionRatio = 0.0;
        };

        ProcessingStats getLastStats() const { return lastStats_; }
        void clearStats() { lastStats_ = ProcessingStats(); }

        // Callback registration
        void setProgressCallback(ProgressCallback callback) { onProgress_ = callback; }

    private:
        // Processing methods
        std::string removeControlCharacters_(const std::string& text);
        std::string normalizeWhitespace_(const std::string& text);
        std::string normalizeUnicode_(const std::string& text);
        std::string removeHtmlEntities_(const std::string& text);
        std::string truncateIfNeeded_(const std::string& text, int maxSize);
        
        // State
        ProcessingStats lastStats_;

        // Callbacks
        ProgressCallback onProgress_;
};

#endif // DATA_PROCESSOR_HPP