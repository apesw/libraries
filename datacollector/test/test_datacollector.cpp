#include <datacollector>
#include <gtest/gtest.h>

TEST(DataCollector, ExposedThroughCompatibilityTarget) {
    DataCollector collector;
    CrawlerEngine crawler;

    EXPECT_EQ(collector.getState(), DataCollector::Idle);
    EXPECT_EQ(crawler.getState(), CrawlerEngine::Idle);
}