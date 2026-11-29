#include "data_collector.hpp"

#include <iostream>
#include <fstream>
#include <sstream>

DataCollector::DataCollector() : state_(Idle), processManager_(nullptr) {
    pythonScriptPath_ = "../models/python/crawler.py";
}

DataCollector::~DataCollector() {
    if (state_ == Crawling) {
        stopCrawl();
    }
}

void DataCollector::startCrawl(const CrawlConfig& config) {
    if (state_ == Crawling) {
        if (onError_) onError_("Crawl already in progress");
        return;
    }
    
    if (!config.isValid()) {
        if (onError_) onError_("Invalid configuration");
        return;
    }
    
    config_ = config;
    collectedData_.clear();
    pythonOutput_.clear();
    
    int delay = config.constraints.getPerFileDelayMs();
    if (delay <= 0) {
        delay = config.pageDelayMs;
    }
    
    setState_(Crawling);
    executePythonCrawler_();
}

void DataCollector::stopCrawl() {
    if (processManager_) {
        processManager_->stopJob("crawler");
    }
    setState_(Idle);
}

void DataCollector::pauseCrawl() {
    if (state_ == Crawling) {
        setState_(Paused);
    }
}

void DataCollector::resumeCrawl() {
    if (state_ == Paused) {
        setState_(Crawling);
    }
}

bool DataCollector::saveToFile(const std::string& filePath) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for writing: " << filePath << "\n";
        return false;
    }
    
    file << "[\n";
    for (size_t i = 0; i < collectedData_.size(); ++i) {
        const DataRecord& record = collectedData_[i];
        file << "  {\n";
        file << "    \"url\": \"" << record.url << "\",\n";
        file << "    \"title\": \"" << record.title << "\",\n";
        file << "    \"content\": \"" << record.content << "\",\n";
        file << "    \"content_hash\": \"" << record.contentHash << "\",\n";
        file << "    \"source\": \"" << record.source << "\",\n";
        file << "    \"validation_score\": " << record.validationScore << ",\n";
        file << "    \"is_duplicate\": " << (record.isDuplicate ? "true" : "false") << "\n";
        file << "  }";
        if (i < collectedData_.size() - 1) file << ",";
        file << "\n";
    }
    file << "]\n";
    file.close();
    
    return true;
}

bool DataCollector::loadFromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for reading: " << filePath << "\n";
        return false;
    }
    
    // Simple JSON parsing (for production, use a proper JSON library)
    collectedData_.clear();
    
    file.close();
    stats_.totalRecordsCollected = collectedData_.size();
    return true;
}

void DataCollector::executePythonCrawler_() {
    if (!processManager_) {
        processManager_ = std::make_shared<ProcessManager>();
    }
    
    std::vector<std::string> args;
    args.push_back("--query=" + config_.query);
    args.push_back("--limit=" + std::to_string(config_.maxPages));
    args.push_back("--delay=" + std::to_string(config_.pageDelayMs / 1000.0));
    args.push_back("--output=" + (config_.outputPath.empty() ? "./research_data" : config_.outputPath));
    
    std::string pythonProgram = "python3";
    
    args.insert(args.begin(), pythonScriptPath_);
    
    std::cout << "Executing: " << pythonProgram << " with " << args.size() << " args\n";
    
    processManager_->setJobOutputCallback(
        [this](const std::string& jobId, const std::string& output) {
            pythonOutput_ += output;
            if (output.find("results") != std::string::npos) {
                parsePythonOutput_(output);
            }
            std::cout << "[Crawler Output] " << output << "\n";
        }
    );
    
    processManager_->setJobErrorCallback(
        [this](const std::string& jobId, const std::string& error) {
            std::cerr << "[Crawler Error] " << error << "\n";
            if (onError_) onError_(error);
        }
    );
    
    processManager_->setJobFinishedCallback(
        [this](const std::string& jobId, int exitCode) {
            if (exitCode == 0) {
                setState_(Completed);
                if (onDataCollected_) onDataCollected_(collectedData_);
            } else {
                setState_(Error);
                std::string error = "Python crawler exited with code " + std::to_string(exitCode);
                if (onError_) onError_(error);
            }
        }
    );
    
    processManager_->registerJob("crawler", pythonProgram, args);
    processManager_->startJob("crawler");
}

bool DataCollector::parsePythonOutput_(const std::string& jsonOutput) {
    // Simple JSON parsing (for production, use a proper JSON library)
    // This is a placeholder implementation
    return true;
}

void DataCollector::setState_(State newState) {
    state_ = newState;
}
