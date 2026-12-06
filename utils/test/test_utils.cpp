#include <utils>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <string>
#include <vector>

class CsvTest : public ::testing::Test {
  protected:
    void SetUp() override {
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        filePath = std::filesystem::temp_directory_path() /
                   ("utils_test_" + std::to_string(timestamp) + ".csv");
    }

    void TearDown() override { std::filesystem::remove(filePath); }

    void writeCsv(const std::string& contents) {
        std::ofstream file(filePath);
        ASSERT_TRUE(file.is_open());
        file << contents;
        ASSERT_TRUE(file.good());
    }

    std::filesystem::path filePath;
};

TEST_F(CsvTest, ParsesCommaDelimitedFile) {
    writeCsv("name,age\nAda,37\nGrace,85\n");

    csvparse::csv parser;
    ASSERT_EQ(parser.parseFile(filePath.string()), 0);

    EXPECT_EQ(parser.headers, (std::vector<std::string>{"name", "age"}));
    EXPECT_EQ(parser.data,
              (std::vector<std::vector<std::string>>{{"Ada", "37"}, {"Grace", "85"}}));
    EXPECT_EQ(parser.columns, 2);
    EXPECT_EQ(parser.delimeter, ',');
}

TEST_F(CsvTest, DetectsSemicolonDelimitedFile) {
    writeCsv("name;age\nAda;37\n");

    csvparse::csv parser;
    ASSERT_EQ(parser.parseFile(filePath.string()), 0);

    EXPECT_EQ(parser.headers, (std::vector<std::string>{"name", "age"}));
    EXPECT_EQ(parser.data, (std::vector<std::vector<std::string>>{{"Ada", "37"}}));
    EXPECT_EQ(parser.delimeter, ';');
}

TEST_F(CsvTest, FailedFileOpenClearsPreviouslyParsedData) {
    writeCsv("name,age\nAda,37\n");

    csvparse::csv parser;
    ASSERT_EQ(parser.parseFile(filePath.string()), 0);

    const auto missingPath = filePath.string() + ".missing";
    EXPECT_EQ(parser.parseFile(missingPath), 1);
    EXPECT_TRUE(parser.headers.empty());
    EXPECT_TRUE(parser.data.empty());
    EXPECT_EQ(parser.columns, 0);
}

TEST_F(CsvTest, PrintDataReturnsStatusAndWritesRows) {
    writeCsv("name,age\nAda,37\n");

    csvparse::csv parser;
    ASSERT_EQ(parser.parseFile(filePath.string()), 0);

    testing::internal::CaptureStdout();
    EXPECT_EQ(parser.printData(), 0);
    EXPECT_EQ(testing::internal::GetCapturedStdout(), "Ada 37 ");
}

TEST(CsvTestWithoutRows, PrintDataReturnsFailure) {
    csvparse::csv parser;

    EXPECT_EQ(parser.printData(), 1);
}
