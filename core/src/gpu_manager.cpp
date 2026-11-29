#include "gpu_manager.hpp"

#include <algorithm>
#include <exception>
#include <utility>
#include <vector>

namespace {
constexpr int DefaultKernelMemoryMB = 128;

int memoryRequired(const ResourceRequest &request)
{
    return request.estimatedMemoryMB > 0
        ? request.estimatedMemoryMB
        : DefaultKernelMemoryMB;
}
} // namespace

GPUManager::GPUManager()
{
    resourcePool_.totalMemoryMB = 1024;
    resourcePool_.availableMemoryMB = 1024;
    resourcePool_.maxConcurrentKernels = 4;
    resourcePool_.currentRunningKernels = 0;
}

GPUManager::~GPUManager()
{
    shuttingDown_ = true;

    // The manager does not own the kernels. Clear callbacks before requesting
    // cancellation so they cannot call back into an object being destroyed.
    std::vector<IComputeKernel *> runningKernels;
    runningKernels.reserve(kernelQueue_.size());

    for (const auto &request : kernelQueue_) {
        if (request.isRunning && request.resource.kernel != nullptr) {
            IComputeKernel *kernel = request.resource.kernel;
            kernel->setExecutionProgressCallback({});
            kernel->setExecutionCompletedCallback({});
            kernel->setExecutionFailedCallback({});
            kernel->setExecutionCancelledCallback({});
            runningKernels.push_back(kernel);
        }
    }

    kernelQueue_.clear();

    for (IComputeKernel *kernel : runningKernels) {
        kernel->cancel();
    }
}

void GPUManager::setResourcePool(
    int totalMemoryMB,
    int maxConcurrentKernels)
{
    if (totalMemoryMB < 0 || maxConcurrentKernels < 0 ||
        resourcePool_.currentRunningKernels != 0) {
        return;
    }

    resourcePool_.totalMemoryMB = totalMemoryMB;
    resourcePool_.availableMemoryMB = totalMemoryMB;
    resourcePool_.maxConcurrentKernels = maxConcurrentKernels;

    if (resourcesAvailableCallback_) {
        resourcesAvailableCallback_(resourcePool_.availableMemoryMB);
    }

    processQueue();
}

ResourcePool GPUManager::getResourcePool() const
{
    return resourcePool_;
}

bool GPUManager::submitKernel(const ResourceRequest &request)
{
    if (shuttingDown_ || request.kernel == nullptr ||
        request.kernelId.empty() || request.estimatedMemoryMB < 0 ||
        memoryRequired(request) > resourcePool_.totalMemoryMB ||
        findKernel(request.kernelId) != nullptr) {
        if (resourceDeniedCallback_) {
            resourceDeniedCallback_(request.kernelId);
        }
        return false;
    }

    KernelRequest entry;
    entry.resource = request;
    entry.queuePosition = static_cast<int>(kernelQueue_.size());
    entry.isQueued = true;
    entry.isRunning = false;

    kernelQueue_.push_back(std::move(entry));
    sortQueueByPriority();
    processQueue();
    return true;
}

bool GPUManager::cancelKernel(const std::string &kernelId)
{
    auto *request = findKernel(kernelId);
    if (request == nullptr) {
        return false;
    }

    if (request->isQueued && !request->isRunning) {
        kernelQueue_.erase(
            std::remove_if(
                kernelQueue_.begin(),
                kernelQueue_.end(),
                [&kernelId](const KernelRequest &item) {
                    return item.resource.kernelId == kernelId;
                }),
            kernelQueue_.end());

        if (kernelCancelledCallback_) {
            kernelCancelledCallback_(kernelId);
        }
        processQueue();
        return true;
    }

    if (request->isRunning && request->resource.kernel != nullptr) {
        // Resource release occurs when the kernel reports cancellation.
        request->resource.kernel->cancel();
        return true;
    }

    return false;
}

bool GPUManager::cancelAllKernels()
{
    std::vector<std::string> queuedIds;
    std::vector<IComputeKernel *> runningKernels;

    for (const auto &request : kernelQueue_) {
        if (request.isRunning && request.resource.kernel != nullptr) {
            runningKernels.push_back(request.resource.kernel);
        } else if (request.isQueued) {
            queuedIds.push_back(request.resource.kernelId);
        }
    }

    kernelQueue_.erase(
        std::remove_if(
            kernelQueue_.begin(),
            kernelQueue_.end(),
            [](const KernelRequest &request) {
                return request.isQueued && !request.isRunning;
            }),
        kernelQueue_.end());

    for (const auto &kernelId : queuedIds) {
        if (kernelCancelledCallback_) {
            kernelCancelledCallback_(kernelId);
        }
    }

    for (IComputeKernel *kernel : runningKernels) {
        kernel->cancel();
    }

    processQueue();
    return true;
}

bool GPUManager::isKernelRunning(const std::string &kernelId) const
{
    const auto *request = findKernel(kernelId);
    return request != nullptr && request->isRunning;
}

bool GPUManager::isResourceAvailable(const ResourceRequest &request) const
{
    return request.kernel != nullptr &&
           !request.kernelId.empty() &&
           request.estimatedMemoryMB >= 0 &&
           memoryRequired(request) <= resourcePool_.totalMemoryMB &&
           canAllocate(request);
}

int GPUManager::getQueueSize() const
{
    return static_cast<int>(std::count_if(
        kernelQueue_.begin(),
        kernelQueue_.end(),
        [](const KernelRequest &request) {
            return request.isQueued && !request.isRunning;
        }));
}

std::vector<std::string> GPUManager::getRunningKernels() const
{
    std::vector<std::string> running;
    for (const auto &request : kernelQueue_) {
        if (request.isRunning) {
            running.push_back(request.resource.kernelId);
        }
    }
    return running;
}

void GPUManager::setPriority(
    const std::string &kernelId,
    ComputePriority priority)
{
    auto *request = findKernel(kernelId);
    if (request != nullptr && request->isQueued && !request->isRunning) {
        request->resource.priority = priority;
        sortQueueByPriority();
        processQueue();
    }
}

int GPUManager::getUsedMemoryMB() const
{
    return resourcePool_.totalMemoryMB - resourcePool_.availableMemoryMB;
}

int GPUManager::getAvailableMemoryMB() const
{
    return resourcePool_.availableMemoryMB;
}

int GPUManager::getRunningKernelCount() const
{
    return resourcePool_.currentRunningKernels;
}

int GPUManager::getQueuedKernelCount() const
{
    return getQueueSize();
}

void GPUManager::setKernelStartedCallback(KernelStartedCallback callback)
{
    kernelStartedCallback_ = std::move(callback);
}

void GPUManager::setKernelProgressCallback(KernelProgressCallback callback)
{
    kernelProgressCallback_ = std::move(callback);
}

void GPUManager::setKernelCompletedCallback(KernelCompletedCallback callback)
{
    kernelCompletedCallback_ = std::move(callback);
}

void GPUManager::setKernelFailedCallback(KernelFailedCallback callback)
{
    kernelFailedCallback_ = std::move(callback);
}

void GPUManager::setKernelCancelledCallback(KernelCancelledCallback callback)
{
    kernelCancelledCallback_ = std::move(callback);
}

void GPUManager::setResourceAllocatedCallback(
    ResourceAllocatedCallback callback)
{
    resourceAllocatedCallback_ = std::move(callback);
}

void GPUManager::setResourceDeniedCallback(ResourceDeniedCallback callback)
{
    resourceDeniedCallback_ = std::move(callback);
}

void GPUManager::setResourcesAvailableCallback(
    ResourcesAvailableCallback callback)
{
    resourcesAvailableCallback_ = std::move(callback);
}

void GPUManager::onKernelCompleted(
    const std::string &kernelId,
    const OutputMap &output)
{
    const auto *request = findKernel(kernelId);
    if (request == nullptr || !request->isRunning) {
        return;
    }

    releaseResources(kernelId);

    kernelQueue_.erase(
        std::remove_if(
            kernelQueue_.begin(),
            kernelQueue_.end(),
            [&kernelId](const KernelRequest &item) {
                return item.resource.kernelId == kernelId;
            }),
        kernelQueue_.end());

    if (kernelCompletedCallback_) {
        kernelCompletedCallback_(kernelId, output);
    }

    processQueue();
}

void GPUManager::onKernelFailed(
    const std::string &kernelId,
    const std::string &error)
{
    const auto *request = findKernel(kernelId);
    if (request == nullptr || !request->isRunning) {
        return;
    }

    releaseResources(kernelId);

    kernelQueue_.erase(
        std::remove_if(
            kernelQueue_.begin(),
            kernelQueue_.end(),
            [&kernelId](const KernelRequest &item) {
                return item.resource.kernelId == kernelId;
            }),
        kernelQueue_.end());

    if (kernelFailedCallback_) {
        kernelFailedCallback_(kernelId, error);
    }

    processQueue();
}

void GPUManager::onKernelCancelled(const std::string &kernelId)
{
    const auto *request = findKernel(kernelId);
    if (request == nullptr || !request->isRunning) {
        return;
    }

    releaseResources(kernelId);

    kernelQueue_.erase(
        std::remove_if(
            kernelQueue_.begin(),
            kernelQueue_.end(),
            [&kernelId](const KernelRequest &item) {
                return item.resource.kernelId == kernelId;
            }),
        kernelQueue_.end());

    if (kernelCancelledCallback_) {
        kernelCancelledCallback_(kernelId);
    }

    processQueue();
}

void GPUManager::processQueue()
{
    if (shuttingDown_) {
        return;
    }

    if (processingQueue_) {
        processQueueRequested_ = true;
        return;
    }

    processingQueue_ = true;

    // Start one request at a time, then rescan. A kernel may complete
    // synchronously from execute(), which can erase an element from the vector.
    do {
        processQueueRequested_ = false;
        bool startedOne = false;

        for (std::size_t i = 0; i < kernelQueue_.size(); ++i) {
            KernelRequest &request = kernelQueue_[i];

            if (!request.isQueued || request.isRunning ||
                !canAllocate(request.resource)) {
                continue;
            }

            IComputeKernel *kernel = request.resource.kernel;
            const std::string kernelId = request.resource.kernelId;
            if (kernel == nullptr) {
                continue;
            }

            // Reserve and mark the request before installing/dispatching
            // callbacks, so synchronous completion sees a consistent state.
            request.isQueued = false;
            request.isRunning = true;
            kernel->setExecutionProgressCallback(
                [this, kernelId](double progress) {
                    if (!shuttingDown_ && kernelProgressCallback_) {
                        kernelProgressCallback_(kernelId, progress);
                    }
                });

            kernel->setExecutionCompletedCallback(
                [this, kernelId]() {
                    if (!shuttingDown_) {
                        onKernelCompleted(kernelId, OutputMap{});
                    }
                });

            kernel->setExecutionFailedCallback(
                [this, kernelId](const std::string &error) {
                    if (!shuttingDown_) {
                        onKernelFailed(kernelId, error);
                    }
                });

            kernel->setExecutionCancelledCallback(
                [this, kernelId]() {
                    if (!shuttingDown_) {
                        onKernelCancelled(kernelId);
                    }
                });

            allocateResources(request);

            if (isKernelRunning(kernelId) && kernelStartedCallback_) {
                kernelStartedCallback_(kernelId);
            }

            // A callback above may cancel/complete the request synchronously.
            if (isKernelRunning(kernelId)) {
                try {
                    kernel->execute(IComputeKernel::InputMap{});
                } catch (const std::exception &error) {
                    onKernelFailed(kernelId, error.what());
                } catch (...) {
                    onKernelFailed(kernelId, "Unknown exception from kernel execution");
                }
            }

            startedOne = true;
            break; // Restart from the beginning; callbacks may have changed the vector.
        }

        if (!startedOne && !processQueueRequested_) {
            break;
        }
    } while (true);

    processingQueue_ = false;
}

GPUManager::KernelRequest *GPUManager::findKernel(
    const std::string &kernelId)
{
    const auto it = std::find_if(
        kernelQueue_.begin(),
        kernelQueue_.end(),
        [&kernelId](const KernelRequest &request) {
            return request.resource.kernelId == kernelId;
        });

    return it != kernelQueue_.end() ? &(*it) : nullptr;
}

const GPUManager::KernelRequest *GPUManager::findKernel(
    const std::string &kernelId) const
{
    const auto it = std::find_if(
        kernelQueue_.begin(),
        kernelQueue_.end(),
        [&kernelId](const KernelRequest &request) {
            return request.resource.kernelId == kernelId;
        });

    return it != kernelQueue_.end() ? &(*it) : nullptr;
}

void GPUManager::allocateResources(KernelRequest &request)
{
    const int memory = memoryRequired(request.resource);
    resourcePool_.availableMemoryMB -= memory;
    ++resourcePool_.currentRunningKernels;

    if (resourceAllocatedCallback_) {
        resourceAllocatedCallback_(request.resource.kernelId);
    }
}

void GPUManager::releaseResources(const std::string &kernelId)
{
    auto *request = findKernel(kernelId);
    if (request == nullptr || !request->isRunning) {
        return;
    }

    const int memory = memoryRequired(request->resource);

    resourcePool_.availableMemoryMB = std::min(
        resourcePool_.totalMemoryMB,
        resourcePool_.availableMemoryMB + memory);

    resourcePool_.currentRunningKernels =
        std::max(0, resourcePool_.currentRunningKernels - 1);

    request->isRunning = false;

    if (resourcesAvailableCallback_) {
        resourcesAvailableCallback_(resourcePool_.availableMemoryMB);
    }
}

bool GPUManager::canAllocate(const ResourceRequest &request) const
{
    if (request.estimatedMemoryMB < 0) {
        return false;
    }

    const int memory = memoryRequired(request);
    return memory <= resourcePool_.totalMemoryMB &&
           resourcePool_.currentRunningKernels <
               resourcePool_.maxConcurrentKernels &&
           resourcePool_.availableMemoryMB >= memory;
}

void GPUManager::sortQueueByPriority()
{
    std::stable_sort(
        kernelQueue_.begin(),
        kernelQueue_.end(),
        [](const KernelRequest &a, const KernelRequest &b) {
            if (a.isRunning != b.isRunning) {
                return a.isRunning;
            }

            return static_cast<int>(a.resource.priority) >
                   static_cast<int>(b.resource.priority);
        });
}
