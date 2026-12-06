#include "process_manager.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

ProcessManager::ProcessManager() {}

ProcessManager::~ProcessManager() {
    stopAllJobs();
}

void ProcessManager::registerJob(const std::string& id, const std::string& program,
                                 const std::vector<std::string>& args) {
    if (jobExists(id)) {
        std::cerr << "Job already registered: " << id << "\n";
        return;
    }

    ProcessJob job;
    job.id = id;
    job.program = program;
    job.arguments = args;
    job.processId = -1;

    jobs_.push_back(std::move(job));
    std::cout << "Registered job: " << id << " Program: " << program << "\n";
}

void ProcessManager::startJob(const std::string& id) {
    ProcessJob* job = findJob(id);
    if (!job) {
        std::cerr << "Job not found: " << id << "\n";
        if (onJobError_)
            onJobError_(id, "Job not found");
        return;
    }

    if (job->running) {
        std::cerr << "Job already running: " << id << "\n";
        if (onJobError_)
            onJobError_(id, "Job already running");
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "Failed to fork process for job: " << id << "\n";
        if (onJobError_)
            onJobError_(id, "Failed to start process");
        return;
    }

    if (pid == 0) {
        // Child process
        const char* program = job->program.c_str();
        char* argv[job->arguments.size() + 2];

        argv[0] = const_cast<char*>(program);
        for (size_t i = 0; i < job->arguments.size(); ++i) {
            argv[i + 1] = const_cast<char*>(job->arguments[i].c_str());
        }
        argv[job->arguments.size() + 1] = nullptr;

        execvp(program, argv);
        // execvp replaces the process, so this only runs on error
        std::perror("execvp");
        exit(EXIT_FAILURE);
    } else {
        // Parent process
        job->running = true;
        job->available = false;
        job->processId = pid;

        std::cout << "Started job: " << id << " (PID " << pid << ")\n";
        if (onJobStarted_)
            onJobStarted_(id);
    }
}

void ProcessManager::stopJob(const std::string& id) {
    ProcessJob* job = findJob(id);
    if (!job) {
        std::cerr << "Job not found: " << id << "\n";
        return;
    }

    if (!job->running) {
        std::cout << "Job is not running: " << id << "\n";
        return;
    }

    pid_t pid = job->processId;

    // Try to terminate gracefully
    if (kill(pid, SIGTERM) == 0) {
        // Wait up to 3 seconds for graceful termination
        int status;
        for (int i = 0; i < 30; ++i) {
            if (waitpid(pid, &status, WNOHANG) > 0) {
                break;
            }
            usleep(100000); // 100ms
        }

        // If still running, force kill
        if (kill(pid, 0) == 0) {
            std::cerr << "Process didn't finish gracefully, killing: " << id << "\n";
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
        }
    }

    job->running = false;
    job->available = true;
    job->processId = -1;

    std::cout << "Stopped job: " << id << "\n";
}

void ProcessManager::stopAllJobs() {
    for (auto& job : jobs_) {
        if (job.running) {
            stopJob(job.id);
        }
    }
}

bool ProcessManager::isJobRunning(const std::string& id) const {
    const ProcessJob* job = findJob(id);
    return job && job->running;
}

bool ProcessManager::jobExists(const std::string& id) const {
    return findJob(id) != nullptr;
}

void ProcessManager::printJobStatus() const {
    std::cout << "\n=== Job Status ===\n";
    for (const auto& job : jobs_) {
        std::cout << "ID: " << job.id << " | "
                  << "Status: " << (job.running ? "RUNNING" : "STOPPED") << " | "
                  << "Program: " << job.program << "\n";
    }
    std::cout << "==================\n\n";
}

ProcessManager::ProcessJob* ProcessManager::findJob(const std::string& id) {
    auto it = std::find_if(jobs_.begin(), jobs_.end(), [&id](const ProcessJob& job) { return job.id == id; });
    return (it != jobs_.end()) ? &(*it) : nullptr;
}

const ProcessManager::ProcessJob* ProcessManager::findJob(const std::string& id) const {
    auto it = std::find_if(jobs_.begin(), jobs_.end(), [&id](const ProcessJob& job) { return job.id == id; });
    return (it != jobs_.end()) ? &(*it) : nullptr;
}
