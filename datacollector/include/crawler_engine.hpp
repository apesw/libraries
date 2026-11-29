#ifndef CRAWLER_ENGINE_HPP
#define CRAWLER_ENGINE_HPP

#include <vector>
#include <string>
#include <memory>
#include <functional>

#include "data_collector.hpp"
#include "data_validator.hpp"
#include "crawl_config.hpp"
#include "data_record.hpp"
#include "data_processor.hpp"

class CrawlerEngine {
    public:
        using CollectionProgressCallback = std::function<void(int current, int total)>;
        using ValidationProgressCallback = std::function<void(int current, int total)>;
        using ProcessingProgressCallback = std::function<void(int current, int total)>;
        using CompletionCallback = std::function<void(int totalRecords)>;
        using ErrorCallback = std::function<void(const std::string& error)>;

        CrawlerEngine();
        virtual ~CrawlerEngine();

        void startCrawling(const CrawlConfig& config);
        void pauseCrawling();
        void resumeCrawling();
        void stopCrawling();

        std::vector<DataRecord> getCollectedData() const {
            return processedData_; 
        }
        DataValidator::ValidationStats getValidationStats() const;
        DataProcessor::ProcessingStats getProcessingStats() const;
        DataCollector::CrawlStats getCrawlStats() const;

        bool saveProcessedData(const std::string& filePath, const std::string& format = "json");

        enum State {
            Idle,
            Collecting,
            Validating,
            Processing,
            Completed,
            Error
        };

        State getState() const { return state_; }

        // Callback registration
        void setCompletionCallback(CompletionCallback callback) { onCompleted_ = callback; }
        void setErrorCallback(ErrorCallback callback) { onError_ = callback; }
        void setCollectionProgressCallback(CollectionProgressCallback callback) { onCollectionProgress_ = callback; }
        void setValidationProgressCallback(ValidationProgressCallback callback) { onValidationProgress_ = callback; }
        void setProcessingProgressCallback(ProcessingProgressCallback callback) { onProcessingProgress_ = callback; }

    private:
        void startValidation_();
        void startProcessing_();
        void finalizePipeline_();
        void setState_(State newState);
        
        State state_;
        CrawlConfig config_;
        
        std::vector<DataRecord> rawData_;
        std::vector<DataRecord> validatedData_;
        std::vector<DataRecord> processedData_;
        
        std::unique_ptr<DataCollector> collector_;
        std::unique_ptr<DataValidator> validator_;
        std::unique_ptr<DataProcessor> processor_;

        // Callbacks
        CollectionProgressCallback onCollectionProgress_;
        ValidationProgressCallback onValidationProgress_;
        ProcessingProgressCallback onProcessingProgress_;
        CompletionCallback onCompleted_;
        ErrorCallback onError_;
};

#endif // CRAWLER_ENGINE_HPP