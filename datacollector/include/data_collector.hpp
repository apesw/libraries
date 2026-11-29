#ifndef DATA_COLLECTOR_HPP
#define DATA_COLLECTOR_HPP

#include <vector>
#include <string>
#include <memory>
#include <functional>



#include "data_record.hpp"
#include "crawl_config.hpp"
#include "data_source_interface.hpp"
#include "process_manager.hpp"

class DataCollector {
    public:
        using CrawlProgressCallback = std::function<void(int pagesProcessed, int totalPages)>;
        using DataCollectedCallback = std::function<void(const std::vector<DataRecord>& records)>;
        using ErrorCallback = std::function<void(const std::string& errorMessage)>;

        DataCollector();
        virtual ~DataCollector();
        
        void startCrawl(const CrawlConfig& config);        
        void stopCrawl();
        void pauseCrawl();
        void resumeCrawl();     

        enum State {
            Idle,
            Crawling,
            Paused,
            Completed,
            Error
        };

        State getState() const { return state_; }
        bool isCrawling() const { return state_ == Crawling; }

        std::vector<DataRecord> getCollectedData() const { return collectedData_; }

        bool saveToFile(const std::string& filePath);        
        bool loadFromFile(const std::string& filePath);

        struct CrawlStats {
            int pagesRequested = 0;
            int pagesSuccessful = 0;
            int pagesFailed = 0;
            int totalRecordsCollected = 0;
            int totalContentSize = 0;
            double avgPageSize = 0.0;
            
            double getSuccessRate() const {
                return pagesRequested > 0 ? 
                    (double)pagesSuccessful / pagesRequested * 100.0 : 0.0;
            }
        };
        
        CrawlStats getStats() const { return stats_; }

        // Callback registration
        void setProgressCallback(CrawlProgressCallback callback) { onProgress_ = callback; }
        void setDataCollectedCallback(DataCollectedCallback callback) { onDataCollected_ = callback; }
        void setErrorCallback(ErrorCallback callback) { onError_ = callback; }

    private:
        void executePythonCrawler_();
        bool parsePythonOutput_(const std::string& jsonOutput);
        void setState_(State newState);
        
        State state_;
        CrawlConfig config_;
        std::vector<DataRecord> collectedData_;
        std::string pythonOutput_;
        CrawlStats stats_;
        
        std::shared_ptr<ProcessManager> processManager_;
        std::string pythonScriptPath_;

        // Callbacks
        CrawlProgressCallback onProgress_;
        DataCollectedCallback onDataCollected_;
        ErrorCallback onError_;
};

#endif // DATA_COLLECTOR_HPP
