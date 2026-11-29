
#include "byte_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace {

// Binary serialization helpers.
// QDataStream uses big-endian byte order by default.

void writeUint32(std::vector<char> &buffer, uint32_t value)
{
    buffer.push_back(static_cast<char>((value >> 24) & 0xff));
    buffer.push_back(static_cast<char>((value >> 16) & 0xff));
    buffer.push_back(static_cast<char>((value >> 8) & 0xff));
    buffer.push_back(static_cast<char>(value & 0xff));
}

void writeFloat(std::vector<char> &buffer, float value)
{
    static_assert(sizeof(float) == sizeof(uint32_t),
                  "32-bit float required");

    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    writeUint32(buffer, bits);
}

bool readUint32(const std::vector<char> &buffer,
                size_t &position, uint32_t &value)
{
    if (position > buffer.size() ||
        buffer.size() - position < 4)
        return false;

    value =
        (static_cast<uint32_t>(
             static_cast<unsigned char>(buffer[position])) << 24) |
        (static_cast<uint32_t>(
             static_cast<unsigned char>(buffer[position + 1])) << 16) |
        (static_cast<uint32_t>(
             static_cast<unsigned char>(buffer[position + 2])) << 8) |
        static_cast<uint32_t>(
             static_cast<unsigned char>(buffer[position + 3]));

    position += 4;
    return true;
}

bool readFloat(const std::vector<char> &buffer,
               size_t &position, float &value)
{
    uint32_t bits;

    if (!readUint32(buffer, position, bits))
        return false;

    std::memcpy(&value, &bits, sizeof(value));
    return true;
}

} // anonymous namespace


void ByteLanguageModel::initialize(std::mt19937 &random)
{
    weights_.resize(contextSize * alphabetSize * alphabetSize);
    bias_.assign(alphabetSize, 0.0f);

    std::normal_distribution<float> initial(0.0f, 0.01f);

    for (float &weight : weights_)
        weight = initial(random);
}


bool ByteLanguageModel::load(const std::string &path,
                             std::string &error,
                             std::mt19937 *random)
{
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        error = "Cannot open model: " + path;
        return false;
    }

    std::vector<char> buffer(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());

    if (file.bad()) {
        error = "Cannot read model: " + path;
        return false;
    }

    size_t position = 0;

    uint32_t magic = 0;
    uint32_t context = 0;
    uint32_t alphabet = 0;

    if (!readUint32(buffer, position, magic) ||
        !readUint32(buffer, position, context) ||
        !readUint32(buffer, position, alphabet)) {
        error = "Unsupported or invalid model file: " + path;
        return false;
    }

    if (magic != 0x424c4d31 ||
        context != contextSize ||
        alphabet != alphabetSize) {
        error = "Unsupported or invalid model file: " + path;
        return false;
    }

    std::vector<float> bias(alphabetSize);
    std::vector<float> weights(
        contextSize * alphabetSize * alphabetSize);

    for (float &value : bias) {
        if (!readFloat(buffer, position, value)) {
            error = "Corrupt model file: " + path;
            return false;
        }
    }

    for (float &value : weights) {
        if (!readFloat(buffer, position, value)) {
            error = "Corrupt model file: " + path;
            return false;
        }
    }

    if (!std::all_of(
            bias.begin(), bias.end(),
            [](float value) { return std::isfinite(value); }) ||
        !std::all_of(
            weights.begin(), weights.end(),
            [](float value) { return std::isfinite(value); })) {
        error = "Model contains invalid weights: " + path;
        return false;
    }

    // Optional saved random generator state.
    if (position < buffer.size()) {

        if (buffer.size() - position > 32768) {
            error = "Corrupt random state in model: " + path;
            return false;
        }

        uint32_t marker = 0;
        uint32_t stateSize = 0;

        if (!readUint32(buffer, position, marker) ||
            !readUint32(buffer, position, stateSize) ||
            stateSize > 32760 ||
            stateSize != buffer.size() - position) {
            error = "Corrupt random state in model: " + path;
            return false;
        }

        std::string state(
            buffer.data() + position,
            stateSize);

        position += stateSize;

        std::istringstream input(state);
        std::mt19937 savedRandom;

        const bool randomParsed =
            static_cast<bool>(input >> savedRandom);

        if (randomParsed && !input.eof())
            input >> std::ws;

        if (marker != 0x524e4731 ||
            position != buffer.size() ||
            !randomParsed ||
            !input.eof()) {
            error = "Corrupt random state in model: " + path;
            return false;
        }

        if (random)
            *random = savedRandom;
    }

    weights_ = std::move(weights);
    bias_ = std::move(bias);

    return true;
}


bool ByteLanguageModel::save(const std::string &path,
                             const std::mt19937 &random,
                             std::string &error) const
{
    const fs::path modelPath(path);
    const fs::path directory = modelPath.parent_path();

    std::error_code ec;

    if (!directory.empty()) {
        fs::create_directories(directory, ec);

        if (ec) {
            error = "Cannot create model directory: " +
                    directory.string() + ": " + ec.message();
            return false;
        }
    }

    std::vector<char> buffer;

    // Model header.
    writeUint32(buffer, 0x424c4d31);
    writeUint32(buffer, static_cast<uint32_t>(contextSize));
    writeUint32(buffer, static_cast<uint32_t>(alphabetSize));

    // Bias values.
    for (float value : bias_)
        writeFloat(buffer, value);

    // Weight values.
    for (float value : weights_)
        writeFloat(buffer, value);

    // Random generator state.
    std::ostringstream randomState;
    randomState << random;

    const std::string state = randomState.str();

    if (state.size() > 32760) {
        error = "Random state is too large to save";
        return false;
    }

    writeUint32(buffer, 0x524e4731);
    writeUint32(buffer, static_cast<uint32_t>(state.size()));

    buffer.insert(buffer.end(), state.begin(), state.end());

    // Write to a temporary file first.
    const fs::path temporaryPath = path + ".tmp";

    {
        std::ofstream file(
            temporaryPath,
            std::ios::binary | std::ios::trunc);

        if (!file) {
            error = "Cannot save model: " + temporaryPath.string();
            return false;
        }

        file.write(buffer.data(),
                   static_cast<std::streamsize>(buffer.size()));

        file.flush();

        if (!file) {
            error = "Error writing model: " + temporaryPath.string();
            file.close();

            fs::remove(temporaryPath, ec);
            return false;
        }
    }

    // Replace the destination with the completed temporary file.
    fs::rename(temporaryPath, modelPath, ec);

    if (ec) {
        error = "Cannot finalize model save: " + ec.message();

        std::error_code cleanupError;
        fs::remove(temporaryPath, cleanupError);

        return false;
    }

    return true;
}


void ByteLanguageModel::calculateLogits(
    const std::string &text,
    size_t offset,
    std::array<float, alphabetSize> &logits) const
{
    for (int c = 0; c < alphabetSize; ++c)
        logits[c] = bias_[c];

    for (int i = 0; i < contextSize; ++i) {

        const auto byte =
            static_cast<unsigned char>(text[offset + i]);

        const size_t row =
            (i * alphabetSize + byte) * alphabetSize;

        for (int c = 0; c < alphabetSize; ++c)
            logits[c] += weights_[row + c];
    }
}


bool ByteLanguageModel::generate(
    const std::string &prompt,
    int maxBytes,
    std::mt19937 &random,
    std::string &continuation,
    std::string &error) const
{
    if (weights_.size() != contextSize * alphabetSize * alphabetSize ||
        bias_.size() != alphabetSize ||
        prompt.empty() ||
        maxBytes <= 0) {

        error = "Model or generation input is invalid";
        return false;
    }

    // Keep the last contextSize bytes and left-pad with spaces.
    std::string context;

    if (prompt.size() > contextSize)
        context = prompt.substr(prompt.size() - contextSize);
    else
        context = prompt;

    if (context.size() < contextSize)
        context.insert(0, contextSize - context.size(), ' ');

    std::string generated;

    int remaining = 0;
    int lower = 0x80;
    int upper = 0xbf;

    for (int i = 0; i < maxBytes; ++i) {

        std::array<float, alphabetSize> logits;

        calculateLogits(context, 0, logits);

        if (!std::all_of(
                logits.begin(), logits.end(),
                [](float value) { return std::isfinite(value); })) {

            error = "Model produced invalid prediction scores";
            return false;
        }

        std::array<double, alphabetSize> probabilities{};
        std::array<bool, alphabetSize> allowedBytes{};

        float maxLogit =
            -std::numeric_limits<float>::infinity();

        for (int c = 0; c < alphabetSize; ++c) {

            allowedBytes[c] = remaining > 0
                ? (c >= lower && c <= upper)
                : ((c >= 0x20 && c <= 0x7e) ||
                   c == '\n' ||
                   c == '\t' ||
                   (c >= 0xc2 && c <= 0xdf && maxBytes - i >= 2) ||
                   (c >= 0xe0 && c <= 0xef && maxBytes - i >= 3) ||
                   (c >= 0xf0 && c <= 0xf4 && maxBytes - i >= 4));

            if (allowedBytes[c])
                maxLogit = std::max(maxLogit, logits[c]);
        }

        for (int c = 0; c < alphabetSize; ++c) {

            if (allowedBytes[c]) {
                probabilities[c] = std::exp(
                    (static_cast<double>(logits[c]) - maxLogit) / 0.8);
            }
        }

        const int next =
            std::discrete_distribution<int>(
                probabilities.begin(),
                probabilities.end())(random);

        // Restrict continuation bytes to valid UTF-8,
        // including overlong and surrogate exclusions.
        if (remaining > 0) {

            --remaining;
            lower = 0x80;
            upper = 0xbf;

        } else if (next >= 0xc2) {

            remaining = next < 0xe0 ? 1 :
                        (next < 0xf0 ? 2 : 3);

            lower = next == 0xe0 ? 0xa0 :
                    (next == 0xf0 ? 0x90 : 0x80);

            upper = next == 0xed ? 0x9f :
                    (next == 0xf4 ? 0x8f : 0xbf);
        }

        const char byte = static_cast<char>(next);

        generated.push_back(byte);

        context.erase(0, 1);
        context.push_back(byte);
    }

    continuation = std::move(generated);

    return true;
}
