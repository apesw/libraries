#pragma once

#include "compute_types.hpp"
#include <functional>
#include <string>

class Computing {
  public:
    using TimeRequestedCallback = std::function<void(const std::string& model, ComputePriority priority)>;
    using TimeReleasedCallback = std::function<void(const std::string& model)>;
    using ComputingGrantedCallback = std::function<void(const std::string& model)>;

    Computing() {}

    void requestTime(const std::string& model, ComputePriority priority) {
        if (onTimeRequested_)
            onTimeRequested_(model, priority);
    }

    void releaseTime(const std::string& model) {
        if (onTimeReleased_)
            onTimeReleased_(model);
    }

    // Callback registration
    void setTimeRequestedCallback(TimeRequestedCallback callback) {
        onTimeRequested_ = callback;
    }
    void setTimeReleasedCallback(TimeReleasedCallback callback) {
        onTimeReleased_ = callback;
    }
    void setComputingGrantedCallback(ComputingGrantedCallback callback) {
        onComputingGranted_ = callback;
    }

  private:
    TimeRequestedCallback onTimeRequested_;
    TimeReleasedCallback onTimeReleased_;
    ComputingGrantedCallback onComputingGranted_;
};