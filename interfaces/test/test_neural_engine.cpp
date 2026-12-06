#include <neural_engine>

#include <gtest/gtest.h>
#include <random>

TEST(NeuralEngine, ExposesAndLinksLibraries) {
    Orchestrator orchestrator;
    DataCollector collector;
    CrawlerEngine crawler;
    ByteLanguageModel model;
    csvparse::csv csv;

    std::mt19937 random(0);
    model.initialize(random);

    EXPECT_FALSE(orchestrator.isInitialized());
    EXPECT_EQ(collector.getState(), DataCollector::Idle);
    EXPECT_EQ(crawler.getState(), CrawlerEngine::Idle);
    EXPECT_FALSE(model.weights().empty());
    EXPECT_EQ(csv.detectDelimeter("a;b"), ';');
}
