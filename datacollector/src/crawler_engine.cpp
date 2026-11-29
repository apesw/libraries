#include "crawler_engine.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

CrawlerEngine::CrawlerEngine() 
    : state_(Idle), 
      collector_(std::make_unique<DataCollector>()),
      validator_(std::make_unique<DataValidator>()),
      processor_(std::make_unique<DataProcessor>()) {
    
    // Set up callbacks for collector
    collector_->setProgressCallback(
        [this](int current, int total) {
            if (onCollectionProgress_) onCollectionProgress_(current, total);
        }
    );
    
    // Set up callbacks for validator
    validator_->setProgressCallback(
        [this](int current, int total) {
            if (onValidationProgress_) onValidationProgress_(current, total);
        }
    );
    
    // Set up callbacks for processor
    processor_->setProgressCallback(
        [this](int current, int total) {
            if (onProcessingProgress_) onProcessingProgress_(current, total);
        }
    );
}

CrawlerEngine::~CrawlerEngine() {}

void CrawlerEngine::startCrawling(const CrawlConfig& config) {
    if (state_ != Idle) {
        if (onError_) onError_("Crawler is already running");
        return;
    }
    
    config_ = config;
    rawData_.clear();
    validatedData_.clear();
    processedData_.clear();
    
    validator_->clearStats();
    processor_->clearStats();
    
    setState_(Collecting);
    
    collector_->startCrawl(config);
}

void CrawlerEngine::pauseCrawling() {
    if (state_ == Collecting) {
        collector_->pauseCrawl();
    }
}

void CrawlerEngine::resumeCrawling() {
    if (state_ == Collecting) {
        collector_->resumeCrawl();
    }
}

void CrawlerEngine::stopCrawling() {
    collector_->stopCrawl();
    setState_(Idle);
}

DataValidator::ValidationStats CrawlerEngine::getValidationStats() const {
    return validator_->getLastStats();
}

DataProcessor::ProcessingStats CrawlerEngine::getProcessingStats() const {
    return processor_->getLastStats();
}

DataCollector::CrawlStats CrawlerEngine::getCrawlStats() const {
    return collector_->getStats();
}

bool CrawlerEngine::saveProcessedData(const std::string& filePath, const std::string& format) {
    if (format == "json") {
        std::ofstream file(filePath);
        if (!file.is_open()) {
            if (onError_) onError_("Failed to open file: " + filePath);
            return false;
        }
        
        file << "[\n";
        for (size_t i = 0; i < processedData_.size(); ++i) {
            const DataRecord& record = processedData_[i];
            file << "  {\n";
            file << "    \"url\": \"" << record.url << "\",\n";
            file << "    \"title\": \"" << record.title << "\",\n";
            file << "    \"content\": \"" << record.content << "\",\n";
            file << "    \"content_hash\": \"" << record.contentHash << "\",\n";
            file << "    \"source\": \"" << record.source << "\",\n";
            file << "    \"validation_score\": " << record.validationScore << "\n";
            file << "  }";
            if (i < processedData_.size() - 1) file << ",";
            file << "\n";
        }
        file << "]\n";
        file.close();
        return true;
        
    } else if (format == "csv") {
        std::ofstream file(filePath);
        if (!file.is_open()) {
            if (onError_) onError_("Failed to open file: " + filePath);
            return false;
        }
        
        file << "URL,Title,ContentSize,Source,ValidationScore\n";
        
        for (const DataRecord& record : processedData_) {
            file << record.url << ","
                 << record.title << ","
                 << record.getContentSize() << ","
                 << record.source << ","
                 << record.validationScore << "\n";
        }
        
        file.close();
        return true;
    }
    
    if (onError_) onError_("Invalid format: use 'json' or 'csv'");
    return false;
}

void CrawlerEngine::setState_(State newState) { state_ = newState; }

void CrawlerEngine::startValidation_() {
    validatedData_ = validator_->validateBatch(rawData_, config_);
    
    if (validatedData_.empty()) {
        std::cerr << "No records passed validation!\n";
        setState_(Completed);
        if (onCompleted_) onCompleted_(0);
        return;
    }
    
    setState_(Processing);
    startProcessing_();
}

void CrawlerEngine::startProcessing_() {
    processedData_ = processor_->processBatch(validatedData_, config_);
    finalizePipeline_();
}

void CrawlerEngine::finalizePipeline_() {
    setState_(Completed);
    if (onCompleted_) onCompleted_(processedData_.size());
}
