#ifndef DATA_CONSTRAINTS_H
#define DATA_CONSTRAINTS_H

#include <string>
#include <sstream>

class DataConstraints {
public:
    // Constructor with default sensible values
    // Max files to load in one batch
    // Delay between batches (ms)
    // -1 = unlimited, otherwise cap total
    // Delay between individual file loads (ms)
    explicit DataConstraints(
        int maxFilesPerBatch = 20,
        int batchDelayMs = 2000,
        int maxTotalFiles = -1,
        int perFileDelayMs = 500
    )
        : maxFilesPerBatch_(maxFilesPerBatch),
          batchDelayMs_(batchDelayMs),
          maxTotalFiles_(maxTotalFiles),
          perFileDelayMs_(perFileDelayMs),
          randomizeDelays_(true)
    {}

    // Getters
    int getMaxFilesPerBatch() const { return maxFilesPerBatch_; }
    int getBatchDelayMs() const { return batchDelayMs_; }
    int getMaxTotalFiles() const { return maxTotalFiles_; }
    int getPerFileDelayMs() const { return perFileDelayMs_; }
    bool isRandomizingDelays() const { return randomizeDelays_; }

    // Setters
    void setMaxFilesPerBatch(int max) {
        if (max > 0) maxFilesPerBatch_ = max;
    }

    void setBatchDelayMs(int delayMs) {
        if (delayMs >= 0) batchDelayMs_ = delayMs;
    }

    void setMaxTotalFiles(int max) {
        maxTotalFiles_ = max;  // -1 means unlimited
    }

    void setPerFileDelayMs(int delayMs) {
        if (delayMs >= 0) perFileDelayMs_ = delayMs;
    }

    void setRandomizeDelays(bool randomize) {
        randomizeDelays_ = randomize;
    }

    // Validation and reporting
    std::string describe() const {
        std::ostringstream desc;

        desc << "DataConstraints:\n";
        desc << "  Max files per batch: " << maxFilesPerBatch_ << "\n";
        desc << "  Delay between batches: " << batchDelayMs_ << " ms\n";
        desc << "  Max total files: "
             << (maxTotalFiles_ < 0
                 ? "unlimited"
                 : std::to_string(maxTotalFiles_))
             << "\n";
        desc << "  Per-file delay: " << perFileDelayMs_ << " ms\n";
        desc << "  Randomize delays: "
             << (randomizeDelays_ ? "yes" : "no") << "\n";

        return desc.str();
    }

    // Preset configurations for common scenarios
    static DataConstraints conservativeMode() {
        return DataConstraints(10, 5000, -1, 1000);
    }

    static DataConstraints balancedMode() {
        return DataConstraints(20, 2000, -1, 500);
    }

    static DataConstraints aggressiveMode() {
        return DataConstraints(50, 1000, -1, 100);
    }

    static DataConstraints testMode() {
        return DataConstraints(20, 100, 20, 50);
    }

private:
    int maxFilesPerBatch_;
    int batchDelayMs_;
    int maxTotalFiles_;
    int perFileDelayMs_;
    bool randomizeDelays_;
};

#endif // DATA_CONSTRAINTS_H