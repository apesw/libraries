#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <cstdint>

class ProcessManager {
    public:
        using JobStartedCallback = std::function<void(const std::string &jobId)>;
        using JobFinishedCallback = std::function<void(const std::string &jobId, int exitCode)>;
        using JobErrorCallback = std::function<void(const std::string &jobId, const std::string &error)>;
        using JobOutputCallback = std::function<void(const std::string &jobId, const std::string &output)>;

        struct ProcessJob {
            std::string id;
            std::string program;
            std::vector<std::string> arguments;
            bool available = true;
            bool running = false;
            int processId = -1;
        };

        ProcessManager();
        ~ProcessManager();

        void registerJob(const std::string &id, const std::string &program, const std::vector<std::string> &args);
        void startJob(const std::string &id);
        void stopJob(const std::string &id);
        void stopAllJobs();
        
        bool isJobRunning(const std::string &id) const;
        bool jobExists(const std::string &id) const;
        
        void printJobStatus() const;

        // Callback registration
        void setJobStartedCallback(JobStartedCallback callback) { onJobStarted_ = callback; }
        void setJobFinishedCallback(JobFinishedCallback callback) { onJobFinished_ = callback; }
        void setJobErrorCallback(JobErrorCallback callback) { onJobError_ = callback; }
        void setJobOutputCallback(JobOutputCallback callback) { onJobOutput_ = callback; }

    private:
        std::vector<ProcessJob> jobs_;
        
        // Callbacks
        JobStartedCallback onJobStarted_;
        JobFinishedCallback onJobFinished_;
        JobErrorCallback onJobError_;
        JobOutputCallback onJobOutput_;
        
        ProcessJob* findJob(const std::string &id);
        const ProcessJob* findJob(const std::string &id) const;
};

#endif // PROCESS_MANAGER_H
