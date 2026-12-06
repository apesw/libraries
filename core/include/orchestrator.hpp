#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

class Orchestrator {
  public:
    using InitializedCallback = std::function<void()>;
    using InitializationFailedCallback = std::function<void(const std::string& error)>;
    using StatusMessageCallback = std::function<void(const std::string& message)>;
    using ErrorOccurredCallback = std::function<void(const std::string& error)>;

    Orchestrator();
    ~Orchestrator();

    bool initialise(const std::string& baseModelPath);
    void processRequest(const std::string& request);
    void handleExpertResult(const std::string& expert, const std::map<std::string, std::string>& result);

    bool isInitialized() const {
        return isInitialized_;
    }

    // Callback registration
    void setInitializedCallback(InitializedCallback callback) {
        onInitialized_ = callback;
    }
    void setInitializationFailedCallback(InitializationFailedCallback callback) {
        onInitializationFailed_ = callback;
    }
    void setStatusMessageCallback(StatusMessageCallback callback) {
        onStatusMessage_ = callback;
    }
    void setErrorOccurredCallback(ErrorOccurredCallback callback) {
        onErrorOccurred_ = callback;
    }

  private:
    void routeCommand_(const std::string& command, const std::vector<std::string>& args);

    std::map<std::string, std::string> buildTrainingRequest_(const std::vector<std::string>& args);
    std::map<std::string, std::string> buildInferenceRequest_(const std::vector<std::string>& args);
    std::map<std::string, std::string> buildCrawlingRequest_(const std::vector<std::string>& args);

    bool isInitialized_ = false;
    std::string baseModelPath_;
    std::string lastRequest_;
    std::map<std::string, std::string> lastContext_;

    // Callbacks
    InitializedCallback onInitialized_;
    InitializationFailedCallback onInitializationFailed_;
    StatusMessageCallback onStatusMessage_;
    ErrorOccurredCallback onErrorOccurred_;
};
