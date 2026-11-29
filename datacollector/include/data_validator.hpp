#ifndef DATA_VALIDATOR_HPP
#define DATA_VALIDATOR_HPP

#include <string>
#include <vector>
#include <functional>

#include "data_record.hpp"
#include "crawl_config.hpp"

class DataValidator {
    public:
        using ValidationProgressCallback = std::function<void(int current, int total)>;
        using ValidationFailedCallback = std::function<void(const std::string& reason)>;

        DataValidator();
        bool validateRecord(DataRecord& record, const CrawlConfig& config);
        std::vector<DataRecord> validateBatch(const std::vector<DataRecord>& batch, const CrawlConfig& config);

        void setSeenHashes(const std::vector<std::string>& hashes);

        struct ValidationStats {
            int totalRecords = 0;
            int validRecords = 0;
            int invalidRecords = 0;
            int duplicateRecords = 0;
            int oversizedRecords = 0;
            int undersizedRecords = 0;
            
            double getValidRatio() const {
                return totalRecords > 0 ? (double)validRecords / totalRecords * 100.0 : 0.0;
            }
        };

        ValidationStats getLastStats() const { return lastStats_; }
        void clearStats() { lastStats_ = ValidationStats(); }

        // Callback registration
        void setProgressCallback(ValidationProgressCallback callback) { onProgress_ = callback; }
        void setFailedCallback(ValidationFailedCallback callback) { onFailed_ = callback; }
    
    private:
        bool validateFormat_(const DataRecord& record);
        bool validateContent_(DataRecord& record, const CrawlConfig& config);
        bool validateDuplication_(DataRecord& record);

        // Helper methods
        std::string computeHash_(const std::string& content);
        bool isValidEncoding_(const std::string& text);
        bool containsSuspiciousPatterns_(const std::string& text);
        
        // State
        std::vector<std::string> seenHashes_;
        ValidationStats lastStats_;

        // Callbacks
        ValidationProgressCallback onProgress_;
        ValidationFailedCallback onFailed_;
};
#endif // DATA_VALIDATOR_HPP