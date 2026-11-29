#ifndef GPU_MANAGER_HPP
#define GPU_MANAGER_HPP

#include <functional>
#include <string>
#include <vector>

#include "compute_kernel.hpp"

struct ResourceRequest {
    std::string kernelId;
    IComputeKernel *kernel = nullptr;
    ComputePriority priority{};
    int estimatedMemoryMB = 0;
    int estimatedDurationMS = 0;
};

struct ResourcePool {
    int totalMemoryMB = 0;
    int availableMemoryMB = 0;
    int maxConcurrentKernels = 0;
    int currentRunningKernels = 0;
};

class GPUManager {
public:
    using OutputMap = IComputeKernel::InputMap;

    using KernelStartedCallback =
        std::function<void(const std::string &)>;
    using KernelProgressCallback =
        std::function<void(const std::string &, double)>;
    using KernelCompletedCallback =
        std::function<void(const std::string &, const OutputMap &)>;
    using KernelFailedCallback =
        std::function<void(const std::string &, const std::string &)>;
    using KernelCancelledCallback =
        std::function<void(const std::string &)>;

    using ResourceAllocatedCallback =
        std::function<void(const std::string &)>;
    using ResourceDeniedCallback =
        std::function<void(const std::string &)>;
    using ResourcesAvailableCallback =
        std::function<void(int)>;

    GPUManager();
    ~GPUManager();

    GPUManager(const GPUManager &) = delete;
    GPUManager &operator=(const GPUManager &) = delete;
    GPUManager(GPUManager &&) = delete;
    GPUManager &operator=(GPUManager &&) = delete;

    // Resource management
    void setResourcePool(int totalMemoryMB, int maxConcurrentKernels);
    ResourcePool getResourcePool() const;

    // Kernel submission
    bool submitKernel(const ResourceRequest &request);
    bool cancelKernel(const std::string &kernelId);
    bool cancelAllKernels();

    // Query status
    bool isKernelRunning(const std::string &kernelId) const;
    bool isResourceAvailable(const ResourceRequest &request) const;
    int getQueueSize() const;
    std::vector<std::string> getRunningKernels() const;

    // Priority management
    void setPriority(const std::string &kernelId, ComputePriority priority);

    // Statistics
    int getUsedMemoryMB() const;
    int getAvailableMemoryMB() const;
    int getRunningKernelCount() const;
    int getQueuedKernelCount() const;

    // Callback registration
    void setKernelStartedCallback(KernelStartedCallback callback);
    void setKernelProgressCallback(KernelProgressCallback callback);
    void setKernelCompletedCallback(KernelCompletedCallback callback);
    void setKernelFailedCallback(KernelFailedCallback callback);
    void setKernelCancelledCallback(KernelCancelledCallback callback);

    void setResourceAllocatedCallback(ResourceAllocatedCallback callback);
    void setResourceDeniedCallback(ResourceDeniedCallback callback);
    void setResourcesAvailableCallback(ResourcesAvailableCallback callback);

private:
    struct KernelRequest {
        ResourceRequest resource;
        int queuePosition = 0;
        bool isRunning = false;
        bool isQueued = true;
    };

    ResourcePool resourcePool_;
    std::vector<KernelRequest> kernelQueue_;

    KernelStartedCallback kernelStartedCallback_;
    KernelProgressCallback kernelProgressCallback_;
    KernelCompletedCallback kernelCompletedCallback_;
    KernelFailedCallback kernelFailedCallback_;
    KernelCancelledCallback kernelCancelledCallback_;

    ResourceAllocatedCallback resourceAllocatedCallback_;
    ResourceDeniedCallback resourceDeniedCallback_;
    ResourcesAvailableCallback resourcesAvailableCallback_;

    // Prevent re-entrant queue processing when a kernel completes synchronously.
    bool processingQueue_ = false;
    bool processQueueRequested_ = false;
    bool shuttingDown_ = false;

    KernelRequest *findKernel(const std::string &kernelId);
    const KernelRequest *findKernel(const std::string &kernelId) const;

    void allocateResources(KernelRequest &request);
    void releaseResources(const std::string &kernelId);
    bool canAllocate(const ResourceRequest &request) const;

    void sortQueueByPriority();
    void processQueue();

    void onKernelCompleted(
        const std::string &kernelId,
        const OutputMap &output);
    void onKernelFailed(
        const std::string &kernelId,
        const std::string &error);
    void onKernelCancelled(const std::string &kernelId);
};

#endif // GPU_MANAGER_HPP
