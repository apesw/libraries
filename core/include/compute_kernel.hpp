
#ifndef COMPUTE_KERNEL_H
#define COMPUTE_KERNEL_H

#include <functional>
#include <string>
#include <unordered_map>

#include "compute_types.hpp"

class IComputeKernel {
  public:
    using InputMap = std::unordered_map<std::string, std::string>;

    // Event callbacks
    using StartedCallback = std::function<void()>;
    using ProgressCallback = std::function<void(double)>;
    using CompletedCallback = std::function<void()>;
    using FailedCallback = std::function<void(const std::string&)>;
    using CancelledCallback = std::function<void()>;

    virtual ~IComputeKernel() = default;

    // Kernel information
    virtual std::string kernelName() const = 0;

    // Execution
    virtual void execute(const InputMap& input) = 0;
    virtual void cancel() = 0;
    virtual bool isExecuting() const = 0;
    virtual ComputePriority getPriority() const = 0;

    // Event callback registration
    virtual void setExecutionStartedCallback(StartedCallback callback) {
        executionStartedCallback_ = std::move(callback);
    }

    virtual void setExecutionProgressCallback(ProgressCallback callback) {
        executionProgressCallback_ = std::move(callback);
    }

    virtual void setExecutionCompletedCallback(CompletedCallback callback) {
        executionCompletedCallback_ = std::move(callback);
    }

    virtual void setExecutionFailedCallback(FailedCallback callback) {
        executionFailedCallback_ = std::move(callback);
    }

    virtual void setExecutionCancelledCallback(CancelledCallback callback) {
        executionCancelledCallback_ = std::move(callback);
    }

  protected:
    // Event notification helpers
    void notifyExecutionStarted() {
        if (executionStartedCallback_)
            executionStartedCallback_();
    }

    void notifyExecutionProgress(double progress) {
        if (executionProgressCallback_)
            executionProgressCallback_(progress);
    }

    void notifyExecutionCompleted() {
        if (executionCompletedCallback_)
            executionCompletedCallback_();
    }

    void notifyExecutionFailed(const std::string& error) {
        if (executionFailedCallback_)
            executionFailedCallback_(error);
    }

    void notifyExecutionCancelled() {
        if (executionCancelledCallback_)
            executionCancelledCallback_();
    }

  private:
    StartedCallback executionStartedCallback_;
    ProgressCallback executionProgressCallback_;
    CompletedCallback executionCompletedCallback_;
    FailedCallback executionFailedCallback_;
    CancelledCallback executionCancelledCallback_;
};

#endif // COMPUTE_KERNEL_H
