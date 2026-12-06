
#ifndef BYTE_MODEL_HPP
#define BYTE_MODEL_HPP

#include <array>
#include <cstddef>
#include <random>
#include <string>
#include <vector>

class ByteLanguageModel {
  public:
    static constexpr int alphabetSize = 256;
    static constexpr int contextSize = 4;

    void initialize(std::mt19937& random);

    bool load(const std::string& path, std::string& error, std::mt19937* random = nullptr);

    bool save(const std::string& path, const std::mt19937& random, std::string& error) const;

    void calculateLogits(const std::string& text, std::size_t offset, std::array<float, alphabetSize>& logits) const;

    bool generate(const std::string& prompt, int maxBytes, std::mt19937& random, std::string& continuation,
                  std::string& error) const;

    std::vector<float>& weights() {
        return weights_;
    }
    std::vector<float>& bias() {
        return bias_;
    }

  private:
    std::vector<float> weights_;
    std::vector<float> bias_;
};

#endif // BYTE_MODEL_HPP
