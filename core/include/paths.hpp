
#ifndef PATHS_H
#define PATHS_H

#include <memory>
#include <string>

class PathManager {
  public:
    // Singleton pattern
    static PathManager& instance() {
        static PathManager mgr;
        return mgr;
    }

    // Path configuration
    void setModelsPath(const std::string& path);
    void setTrainingDataPath(const std::string& path);
    void setLearningDataPath(const std::string& path);
    void setResearchDataPath(const std::string& path);

    // Path retrieval
    std::string getModelsPath() const {
        return modelsPath_;
    }
    std::string getTrainingDataPath() const {
        return trainingDataPath_;
    }
    std::string getLearningDataPath() const {
        return learningDataPath_;
    }
    std::string getResearchDataPath() const {
        return researchDataPath_;
    }

    // Validation
    bool validateModelsPath() const;
    bool validateTrainingDataPath() const;
    bool validateLearningDataPath() const;
    bool validateResearchDataPath() const;

    // Create missing directories
    bool ensureModelsPathExists();
    bool ensureTrainingDataPathExists();
    bool ensureLearningDataPathExists();
    bool ensureResearchDataPathExists();

    // Utility methods
    std::string getFullModelPath(const std::string& modelName) const;
    std::string getFullTrainingDataPath(const std::string& filename) const;
    std::string getFullLearningResultPath(const std::string& filename) const;
    std::string getFullResearchDataPath(const std::string& filename) const;

    // Reset to defaults
    void resetToDefaults();

    // Status reporting
    std::string describe() const;

  private:
    PathManager();
    ~PathManager() = default;

    // Prevent copying
    PathManager(const PathManager&) = delete;
    PathManager& operator=(const PathManager&) = delete;

    // Default paths relative to project root
    std::string modelsPath_;
    std::string trainingDataPath_;
    std::string learningDataPath_;
    std::string researchDataPath_;

    bool pathExists(const std::string& path) const;
    bool createPathIfNeeded(const std::string& path);
};

#endif // PATHS_H
