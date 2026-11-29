
#include "paths.hpp"

#include <filesystem>
#include <system_error>
#include <sstream>
#include <cstdlib>

namespace fs = std::filesystem;

// Constructor
PathManager::PathManager()
{
    resetToDefaults();
}

// Set paths
void PathManager::setModelsPath(const std::string &path)
{
    modelsPath_ = fs::path(path).lexically_normal().string();
}

void PathManager::setTrainingDataPath(const std::string &path)
{
    trainingDataPath_ = fs::path(path).lexically_normal().string();
}

void PathManager::setLearningDataPath(const std::string &path)
{
    learningDataPath_ = fs::path(path).lexically_normal().string();
}

void PathManager::setResearchDataPath(const std::string &path)
{
    researchDataPath_ = fs::path(path).lexically_normal().string();
}

// Path validation
bool PathManager::pathExists(const std::string &path) const
{
    if (path.empty())
        return false;

    std::error_code ec;

    return fs::is_directory(fs::path(path), ec) && !ec;
}

bool PathManager::validateModelsPath() const
{
    return pathExists(modelsPath_);
}

bool PathManager::validateTrainingDataPath() const
{
    return pathExists(trainingDataPath_);
}

bool PathManager::validateLearningDataPath() const
{
    return pathExists(learningDataPath_);
}

bool PathManager::validateResearchDataPath() const
{
    return pathExists(researchDataPath_);
}

// Create directories if needed
bool PathManager::createPathIfNeeded(const std::string &path)
{
    if (path.empty())
        return false;

    std::error_code ec;

    if (fs::exists(path, ec)) {
        if (ec)
            return false;

        return fs::is_directory(path, ec) && !ec;
    }

    if (ec)
        return false;

    fs::create_directories(path, ec);

    if (ec)
        return false;

    return fs::is_directory(path, ec) && !ec;
}

bool PathManager::ensureModelsPathExists()
{
    return createPathIfNeeded(modelsPath_);
}

bool PathManager::ensureTrainingDataPathExists()
{
    return createPathIfNeeded(trainingDataPath_);
}

bool PathManager::ensureLearningDataPathExists()
{
    return createPathIfNeeded(learningDataPath_);
}

bool PathManager::ensureResearchDataPathExists()
{
    return createPathIfNeeded(researchDataPath_);
}

// Full path construction
std::string PathManager::getFullModelPath(const std::string &modelName) const
{
    return (fs::path(modelsPath_) / modelName).lexically_normal().string();
}

std::string PathManager::getFullTrainingDataPath(const std::string &filename) const
{
    return (fs::path(trainingDataPath_) / filename).lexically_normal().string();
}

std::string PathManager::getFullLearningResultPath(const std::string &filename) const
{
    return (fs::path(learningDataPath_) / filename).lexically_normal().string();
}

std::string PathManager::getFullResearchDataPath(const std::string &filename) const
{
    return (fs::path(researchDataPath_) / filename).lexically_normal().string();
}

// Reset paths to defaults
void PathManager::resetToDefaults()
{
    // Project-relative default directories
    modelsPath_ = "data/models";
    trainingDataPath_ = "data/training";
    learningDataPath_ = "data/learning";
    researchDataPath_ = "data/research";
}

// Status reporting
std::string PathManager::describe() const
{
    std::ostringstream stream;

    stream << "PathManager Status\n";
    stream << "------------------\n";

    stream << "Models Path:        " << modelsPath_
           << " [" << (validateModelsPath() ? "Valid" : "Missing") << "]\n";

    stream << "Training Data Path: " << trainingDataPath_
           << " [" << (validateTrainingDataPath() ? "Valid" : "Missing") << "]\n";

    stream << "Learning Data Path: " << learningDataPath_
           << " [" << (validateLearningDataPath() ? "Valid" : "Missing") << "]\n";

    stream << "Research Data Path: " << researchDataPath_
           << " [" << (validateResearchDataPath() ? "Valid" : "Missing") << "]\n";

    return stream.str();
}
