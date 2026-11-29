#include "orchestrator.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>

Orchestrator::Orchestrator()
    : isInitialized_(false)
{
}

Orchestrator::~Orchestrator()
{
}

bool Orchestrator::initialise(const std::string &baseModelPath)
{
    std::ifstream file(baseModelPath);
    if (!file.good()) {
        std::string error = "Base model not found: " + baseModelPath;
        std::cerr << error << "\n";
        if (onInitializationFailed_) onInitializationFailed_(error);
        return false;
    }
    
    baseModelPath_ = baseModelPath;
    isInitialized_ = true;
    
    std::string msg = "Orchestrator configured with base path: " + baseModelPath;
    if (onStatusMessage_) onStatusMessage_(msg);
    if (onInitialized_) onInitialized_();
    
    return true;
}

void Orchestrator::processRequest(const std::string &request)
{
    if (!isInitialized_) {
        if (onErrorOccurred_) onErrorOccurred_("Orchestrator not initialized. Call initialise() first.");
        return;
    }
    
    lastRequest_ = request;
    
    // Parse the request - split by space to get command and args
    std::istringstream iss(request);
    std::string command;
    iss >> command;
    
    std::transform(command.begin(), command.end(), command.begin(), ::tolower);
    
    std::vector<std::string> args;
    std::string arg;
    while (iss >> arg) {
        args.push_back(arg);
    }
    
    std::cout << "Orchestrator processing: " << command << " with " << args.size() << " args\n";
    
    routeCommand_(command, args);
}

void Orchestrator::handleExpertResult(const std::string &expert, const std::map<std::string, std::string> &result)
{
    std::cout << "Orchestrator received result from: " << expert << "\n";
    
    lastContext_ = result;
    
    if (expert == "trainer" || expert == "training") {
        std::string msg = "Training complete";
        if (onStatusMessage_) onStatusMessage_(msg);
        
    } else if (expert == "inference" || expert == "learning") {
        std::string msg = "Inference complete";
        if (onStatusMessage_) onStatusMessage_(msg);
        
    } else if (expert == "crawler") {
        std::string msg = "Crawling complete";
        if (onStatusMessage_) onStatusMessage_(msg);
        
    } else {
        std::cerr << "Unknown expert type: " << expert << "\n";
        if (onErrorOccurred_) onErrorOccurred_("Unknown expert: " + expert);
    }
}

void Orchestrator::routeCommand_(const std::string &command, const std::vector<std::string> &args)
{
    if (command == "/train" || command == "train") {
        auto config = buildTrainingRequest_(args);
        if (onStatusMessage_) onStatusMessage_("Routing to Training expert...");
        
    } else if (command == "/learn" || command == "learn" || 
               command == "/infer" || command == "infer") {
        auto config = buildInferenceRequest_(args);
        if (onStatusMessage_) onStatusMessage_("Routing to Inference expert...");
        
    } else if (command == "/crawl" || command == "crawl") {
        auto config = buildCrawlingRequest_(args);
        if (onStatusMessage_) onStatusMessage_("Routing to Crawler expert...");
        
    } else {
        if (onStatusMessage_) onStatusMessage_("Processing request: " + lastRequest_);
        
        std::string lower_request = lastRequest_;
        std::transform(lower_request.begin(), lower_request.end(), lower_request.begin(), ::tolower);
        
        if (lower_request.find("train") != std::string::npos) {
            auto config = buildTrainingRequest_(std::vector<std::string>());
        } else if (lower_request.find("learn") != std::string::npos || 
                   lower_request.find("infer") != std::string::npos) {
            auto config = buildInferenceRequest_(std::vector<std::string>());
        } else if (lower_request.find("crawl") != std::string::npos || 
                   lower_request.find("collect") != std::string::npos) {
            auto config = buildCrawlingRequest_(std::vector<std::string>());
        } else {
            if (onErrorOccurred_) onErrorOccurred_("Unknown command: " + command);
        }
    }
}

std::map<std::string, std::string> Orchestrator::buildTrainingRequest_(const std::vector<std::string> &args)
{
    std::map<std::string, std::string> config;
    
    config["model_path"] = "./models/model.py";
    config["epochs"] = "10";
    config["batch_size"] = "32";
    config["learning_rate"] = "0.001";
    
    for (const auto& arg : args) {
        if (arg.find("--epochs=") == 0) {
            config["epochs"] = arg.substr(9);
        } else if (arg.find("--batch=") == 0) {
            config["batch_size"] = arg.substr(8);
        } else if (arg.find("--data=") == 0) {
            config["data_path"] = arg.substr(7);
        } else if (arg.find("--lr=") == 0) {
            config["learning_rate"] = arg.substr(5);
        }
    }
    
    config["base_model"] = baseModelPath_;
    return config;
}

std::map<std::string, std::string> Orchestrator::buildInferenceRequest_(const std::vector<std::string> &args)
{
    std::map<std::string, std::string> config;
    
    config["model_path"] = baseModelPath_;
    config["batch_size"] = "32";
    config["max_samples"] = "100";
    
    for (const auto& arg : args) {
        if (arg.find("--model=") == 0) {
            config["model_path"] = arg.substr(8);
        } else if (arg.find("--data=") == 0) {
            config["data_path"] = arg.substr(7);
        } else if (arg.find("--batch=") == 0) {
            config["batch_size"] = arg.substr(8);
        } else if (arg.find("--limit=") == 0) {
            config["max_samples"] = arg.substr(8);
        }
    }
    
    return config;
}

std::map<std::string, std::string> Orchestrator::buildCrawlingRequest_(const std::vector<std::string> &args)
{
    std::map<std::string, std::string> config;
    
    config["query"] = "machine learning";
    config["max_pages"] = "20";
    config["delay_ms"] = "1500";
    
    for (const auto& arg : args) {
        if (arg.find("--query=") == 0) {
            config["query"] = arg.substr(8);
        } else if (arg.find("query=") == 0) {
            config["query"] = arg.substr(6);
        } else if (arg.find("--limit=") == 0) {
            config["max_pages"] = arg.substr(8);
        } else if (arg.find("limit=") == 0) {
            config["max_pages"] = arg.substr(6);
        } else if (arg.find("--delay=") == 0) {
            config["delay_ms"] = arg.substr(8);
        } else if (arg.find("delay=") == 0) {
            config["delay_ms"] = arg.substr(6);
        }
    }
    
    return config;
}
